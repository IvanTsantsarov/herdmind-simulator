#ifndef SIMTOOLS_H
#define SIMTOOLS_H

#include <QVector>
#include <QVector2D>
#include <QSettings>
#include "hardware/collar/collar.h"
#include "hardware/loradev_sim.h"

#define AES_BYTES_LEN 16

class QPushButton;
class QTextEdit;

class SimTools
{
public:

private:

    bool mIsDebuggerAttached = false;

    //////////////////////////////////////////
    /// Lorawan simulation
    //////////////////////////////////////////

    // Read them from settins file
    QString mAppId; // generated in chirpstack after creating new application, should be in settings
    QString mBolusProfileId, mCollarProfileId, mGatewayProfileId;

public:
    SimTools(const QSettings &settings);

    inline QString appId(){ return mAppId; }
    QString profileId(LoraDevSim::Profile profile);


    struct HarmonicsGenerator {

        float mStep  = 0.0f;

        QVector<float> mAmplitudes;
        QVector<float> mLength;
        QVector<QVector2D> mCenters;

        struct Params{  float radius;
                        int count = 10;
                        float ampMin = 1.0f;
                        float ampMax = 1.0f;
                        float wavelenMin = 0.1f;
                        float wavelenMax = 10.0f;
                    };

        HarmonicsGenerator(const Params& p);

        float sum(float x, float y, float angle = 0.0f);
    };



    static QVector2D rotated( const QVector2D& v, float deg);

    static float clamped(float val, float min = 0.0f, float max = 1.0f);

    static QByteArray encryptAES(const QByteArray& block, const QByteArray &key);
    static QByteArray aesCmac(const QByteArray& data , const QByteArray &key);

    static int gen(int minVal, int maxVal);
    inline static int gen(int maxVal) { return gen(0, maxVal); }
    static QByteArray genHex(int bytesCount, char delimeter = 0);
    static QByteArray genAesKey(){ return genHex(AES_BYTES_LEN); }

    static QByteArray fileRead(const QString& path, bool* isOk = nullptr);
    static bool fileExists(const QString& path);
    static bool fileWrite(const QString& path, const QByteArray& content, bool isOverwrite = true);
    static bool fileCompare(const QString& pathFile1,  const QString& pathFile2 , bool *isOk = nullptr );
    static bool fileIsNewer(const QString& pathFile1,  const QString& pathFile2 );
    static bool fileRestoreResources(const QString& fileName);

    bool sendToChirpStack(const QByteArray& phyPayload);
    bool sendCollar(const Collar& collar);

    inline bool isDebuggerAttached(){ return mIsDebuggerAttached; }

    template< typename T>
    static T readSettingsValue(const QSettings& settings,
                        const QString& section,
                        const QString& paramName)
    {
        QString path = QString("%1/%2").arg(section).arg(paramName);
        QVariant result;
        if( !settings.contains(path) ) {
            qCritical() << "Parameter" << paramName << "missing in" << settings.fileName();
        }else {
            result = settings.value(path);
        }
        return qvariant_cast<T>(result);
    }

    static QString readStringSettingsValue(const QSettings& settings,
                                    const QString& path,
                                    const QString& paramName) {
        return readSettingsValue<QString>(settings, path, paramName);
    }


    static int readIntSettingsValue(const  QSettings& settings,
                             const QString& path,
                             const QString& paramName) {
        return readSettingsValue<int>(settings, path, paramName);
    }

    static QByteArray readBytearraySettingsValue(const  QSettings& settings,
                                    const QString& path,
                                    const QString& paramName) {
        return readSettingsValue<QByteArray>(settings, path, paramName);
    }

    static void clipboardCopy(const QString& txt);

    static void setWidgetImage(QWidget *w, const QImage &img);
    static void setBtnImage(QPushButton *btn, const QImage &img);

    static void setWidgetBackColor(QWidget *w, const QColor &col);

    static QString translateCyrilic(const QString& str);

    static QString bytes2str(quint64 val);

    static QString textEditAnsi(QTextEdit* edit, const QString& txt);
    static bool textEditJump(QTextEdit* edit, int blockNumber);

    static QString symbolStr(uint16_t hexCode) { return QString(QChar(hexCode)); }

};

extern SimTools* gSimTools;

#endif // SIMTOOLS_H
