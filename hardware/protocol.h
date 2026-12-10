#ifndef PROTOCOL_H
#define PROTOCOL_H

#ifdef ONPC
#include "qdebug.h"
#include "qlogging.h"
#endif

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <ctime>

#define PROTOCOL_VERSION 1

#define UNIX_TO_2000 946684800

#define GEO_OFFSET_SCALE 1e6

class Protocol
{
public:
    inline static uint32_t timestamp()
    {
        auto tm = std::time(nullptr);
        return (uint32_t)(tm - UNIX_TO_2000);
    }

    inline static uint32_t readUint32(const uint8_t* array, int offset) {
        return  (static_cast<uint32_t>(array[offset])   << 24)|
                (static_cast<uint32_t>(array[offset+1]) << 16) |
                (static_cast<uint32_t>(array[offset+2]) << 8) |
                (static_cast<uint32_t>(array[offset+3]));

    }
    inline static int writeUint32(uint32_t value, uint8_t* array, int offset) {
        array[offset]   = (value & 0xFF000000) >> 24;
        array[offset+1] = (value & 0x00FF0000) >> 16;
        array[offset+2] = (value & 0x0000FF00) >> 8;
        array[offset+3] =  value & 0x000000FF ;
        return offset + sizeof(uint32_t);
    }

    inline static int16_t readInt16(const uint8_t* array, int offset) {
        int16_t value = (static_cast<int16_t>(array[offset]) << 8) |
                    (static_cast<int16_t>(array[offset+1]));
        // qInfo() << "readInt16" << value;
        return  value;
    }

    inline static int writeInt16(int16_t value, uint8_t* array, int offset) {
        // qInfo() << "writeInt16" << value;
        array[offset]   = (value & 0xFF00) >> 8;
        array[offset+1] =  value & 0x00FF ;
        return offset + sizeof(int16_t);
    }

    inline static int16_t encodeCoordOffset(double  coordDeg, double coordDegCenter) {
        return (coordDeg - coordDegCenter) * GEO_OFFSET_SCALE;
    }

    inline static double decodeCoordOffset(double  offsetDeg, double coordDegCenter) {
        return (offsetDeg / GEO_OFFSET_SCALE) + coordDegCenter;
    }


    inline static uint32_t encodeLat(double latDeg)
    {
        latDeg = std::clamp(latDeg, -90.0, 90.0);
        // map [-90, 90] -> [0, 2^32-1]
        long double u = ( (long double)(latDeg + 90.0L) / 180.0L ) * 4294967295.0L;
        return (uint32_t) llround(u);
    }

    inline static double decodeLat(uint32_t latInt) {
        long double lat = ((long double)latInt / 4294967295.0L) * 180.0L - 90.0L;
        return (double)lat;
    }

    inline static uint32_t encodeLon(double lonDeg)
    {
        lonDeg = std::clamp(lonDeg, -180.0, 180.0);
        // map [-180, 180] -> [0, 2^32-1]
        long double u = ( (long double)(lonDeg + 180.0L) / 360.0L ) * 4294967295.0L;
        return (uint32_t) llround(u);
    }

    inline static double decodeLon(uint32_t lonInt)
    {
        // map [0, 2^32-1] -> [-180, 180]
        long double lon = ((long double)lonInt / 4294967295.0L) * 360.0L - 180.0L;
        return (double)lon;
    }


    #pragma pack(push, 1)

    struct BolusByteArray;

    struct Bolus {

        enum Condition : uint8_t {
            Normal = 0,
            Unavailable = 1,
            Atony = 2,
            Hypomotility = 4,
            Hyperactivity = 8,
            HighTemperature = 16
        };

        inline bool hasCondition(Condition condition) {
            return mCondition & condition;
        }

        inline bool isOk(){ return Condition::Normal == mCondition; }
        inline bool isAvailable(){ return !hasCondition(Condition::Unavailable); }
        inline bool hasAtony(){ return hasCondition(Condition::Atony); }
        inline bool hasHypo(){ return hasCondition(Condition::Hypomotility); }
        inline bool hasHiper(){ return hasCondition(Condition::Hyperactivity); }
        inline bool hasTemp(){ return hasCondition(Condition::HighTemperature); }

        uint32_t mTimestamp = timestamp();  // unix timestamp
        uint8_t mCondition = 0;      // see bolus.h
        uint8_t mStatus = 0;          // status
        uint8_t mBattery = 0;        // mBattery level


        inline void fromByteArray(const uint8_t* array) {
            mTimestamp = Protocol::readUint32(array, 0);
            mCondition = array[sizeof(uint32_t)];
            mStatus      = array[sizeof(uint32_t)+1];
            mBattery   = array[sizeof(uint32_t)+2];
        }

        inline BolusByteArray toByteArray() const {
            BolusByteArray ba;
            Protocol::writeUint32(mTimestamp, ba, 0);
            ba[sizeof(uint32_t)]  = mCondition;
            ba[sizeof(uint32_t)+1]= mStatus;
            ba[sizeof(uint32_t)+2]= mBattery;
            return ba;
        }
    };

    struct CollarByteArray;

    struct Collar {
        enum struct Event : uint8_t {
            None = 0,

            // Only uplink
            Full = 10, // when sending position
            Small = 11,  // when not sending position

            // Only downlink
            Light = 20, // turn on light signal
            Sound = 21, // turn on sound signal
            Shock = 22, // turn on shock signal

            FenceOn = 23,
            FenceOff = 24,

            Ble = 25,   // turn on bluetooth

            Pos = 26,   // request position

            Idle = 27,  // set idle mode
            Track = 28, // set tracking mode
            Rest = 29,  // set resting mode
        };

        Event mEvent = Event::None;       // mEvent type level
        uint8_t mStatus = 0;        // signal level
        uint8_t mBattery = 0;     // mBattery level
        uint32_t mTimestamp = timestamp();  // unix timestamp
        uint32_t mLatitude = 0;   // positioning mLatitude
        uint32_t mLongitude = 0;  // positioning mLongitude

        inline void fromByteArray(const uint8_t* array) {
            int offset = 0;
            mEvent   = (Event)array[ offset++ ];
            mStatus    = array[ offset++];
            mBattery = array[ offset++];

            if( Event::Full == mEvent ) {
                mTimestamp = Protocol::readUint32(array, offset); offset += sizeof(uint32_t);
                mLatitude = Protocol::readUint32(array,  offset); offset += sizeof(uint32_t);
                mLongitude = Protocol::readUint32(array, offset); offset += sizeof(uint32_t);
            }
        }

        inline CollarByteArray toByteArray()  const {
            CollarByteArray ba;

            int offset = 0;
            ba[offset++]   = (uint8_t)mEvent;
            ba[offset++] = mStatus;
            ba[offset++] = mBattery;

            if( Event::Full == mEvent ) {
                Protocol::writeUint32(mTimestamp, ba, offset); offset += sizeof(uint32_t);
                Protocol::writeUint32(mLatitude, ba, offset); offset += sizeof(uint32_t);
                Protocol::writeUint32(mLongitude,  ba, offset); offset += sizeof(uint32_t);
            }

            return ba;
        }

        inline void encodeLat(double latDeg)
        {
            mLatitude = Protocol::encodeLat(latDeg);
        }

        inline double decodeLat() {
            return Protocol::decodeLat(mLatitude);
        }

        inline void encodeLon(double lonDeg)
        {
            mLongitude = Protocol::encodeLon(lonDeg);
        }

        inline double decodeLon()
        {
            return Protocol::decodeLon(mLongitude);
        }

        static inline int sizeFull(){ return sizeof(Protocol::CollarByteArray); }
        static inline int sizeSmall(){ return sizeof(uint8_t) * 3; }
    };

    #pragma pack(pop)

    struct BolusByteArray {
        uint8_t mArray[sizeof(Protocol::Bolus)];
        inline operator uint8_t*() {return mArray; }
    };

    struct CollarByteArray {
        uint8_t mArray[sizeof(Protocol::Collar)];
        inline operator uint8_t*() {return mArray; }
    };


    Protocol();
};



#endif // PROTOCOL_H
