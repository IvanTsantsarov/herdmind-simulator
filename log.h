#ifndef LOG_H
#define LOG_H

#include <QObject>
#include <QDebug>
#include <QTextStream>

#define LOG_MAX_FILES 10
#define LOG_DIR "logs"

class QFile;

class Log : public QObject
{
    Q_OBJECT

    const QString mName;
    QFile* mFile = nullptr;
    QTextStream* mStream = nullptr;
    bool mIsSendToInfo, mIsUseQDebug;
    void clear();
    QString makePath(int suffix = -1 );
    uint mNestedCalls = 0;
public:
    explicit Log(const QString& name, bool sendToInfo = true, bool useQDebug = true, QObject *parent = nullptr);
    ~Log() override;
    bool create(bool isAppend = false, size_t maxSizeCount = LOG_MAX_FILES);

    class Line
    {
        QString mStore;
        bool mIsInfo = false;
        QTextStream* mStream = nullptr;

    public:

        // called by Log class
        Line(const QString& str, QTextStream* stream, bool isInfo = false) noexcept
        {
            mStore = str;
            mStream = stream;
            mIsInfo = isInfo;
        }

        // called by other Line class
        Line(const Line& other) noexcept
        {
            mStore = other.mStore;
            mStream = other.mStream;
            mIsInfo = other.mIsInfo;
        }


        ~Line()
        {
            *mStream << mStore;

            if( mIsInfo ) {
                qInfo() << mStore;
            }

            *mStream << '\n';
            mStream->flush();
        }

        template <typename T>
        Line& operator<<(const T& value)
        {
            mStore.append(" ");
            mStore.append(QString("%1").arg(value));
            return *this;
        }

        inline const QString& store(){ return mStore; }
    };

    template <typename T>
    Line operator<<(const T& value)
    {
        Q_ASSERT(mStream);
        Line line(value, mStream, mIsSendToInfo);
        return line;
    }


signals:
};

#endif // LOG_H
