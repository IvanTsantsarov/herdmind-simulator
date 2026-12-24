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
    uint mNestedCalls = 0;
public:
    explicit Log(const QString& name, bool sendToInfo = true, bool useQDebug = true, QObject *parent = nullptr);
    ~Log() override;
    bool create(bool isAppend = false, size_t maxSizeCount = LOG_MAX_FILES);

    class Line
    {
        QTextStream* mStream = nullptr;
        bool mIsStore = false;
        QString mStore;

    public:
        explicit Line(QTextStream* stream, bool isStore)
            : mStream(stream), mIsStore{isStore}
        {}

        Line(Line&& other) noexcept
            : mStream(std::exchange(other.mStream, nullptr))
        {}

        Line(const Line&) = delete;
        Line& operator=(const Line&) = delete;
        Line& operator=(Line&&) = delete;

        ~Line()
        {
            if (mStream) {
                *mStream << Qt::endl;

                if( mIsStore ) {
                    mStore.append("\n");
                }
            }
        }

        template <typename T>
        Line& operator<<(const T& value)
        {
            Q_ASSERT(mStream);
            *mStream << value << ' ';
            if( mIsStore ) {
                mStore.append(QString("%1").arg(value));
                mStore.append(" ");
            }

            return *this;
        }

        inline const QString& store(){ return mStore; }
    };

    template <typename T>
    Line operator<<(const T& value)
    {
        Q_ASSERT(mStream);

        Line line(mStream, mIsSendToInfo);
        line << value;

        if( mIsSendToInfo ) {
            qInfo() << line.store();
        }

        return line;
    }


signals:
};

#endif // LOG_H
