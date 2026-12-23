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
    QString makePath(const QString& name, int suffix = -1 );
public:
    explicit Log(const QString& name, bool sendToInfo = true, bool useQDebug = true, QObject *parent = nullptr);
    virtual ~Log();
    bool create(bool isAppend = false, size_t maxSizeCount = LOG_MAX_FILES);

    template <typename T>
    inline Log& operator<<(const T& value)
    {
        Q_ASSERT(mStream);
        *mStream << value;
        if( mIsSendToInfo ) {
            qInfo() << value;
        }
        mStream->flush();
        return *this;
    }

signals:
};

#endif // LOG_H
