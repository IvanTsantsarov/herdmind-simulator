#include <QFile>
#include <QDir>
#include <QDebug>
#include <QFileInfo>
#include <QTextStream>
#include "log.h"
#include "simtools.h"

Log::Log(const QString& name, bool sendToInfo, bool useQDebug, QObject *parent)
    : QObject{parent}, mPath{name}, mIsSendToInfo(sendToInfo), mIsUseQDebug(useQDebug)
{
    mFile = new QFile(mPath);
}

Log::~Log()
{
    clear();
}

void Log::clear()
{
    if( mFile ) {
        delete mFile;
        mFile = nullptr;
    }

    if(mStream) {
        delete mStream;
        mStream = nullptr;
    }
}


bool Log::create(bool isAppend, size_t maxSizeCount)
{
    // Log should be created only once
    clear();

    QDir dir(LOG_DIR);
    if( !dir.exists(LOG_DIR) ) {
        if( !dir.mkdir(LOG_DIR))
        {
            if( mIsUseQDebug ) {
                qCritical() << "[LOG]Cannot create dir:" << dir.path();
            }else {
                printf("Error:[LOG]Cannot create dir:%s",dir.path().toLocal8Bit().data());
            }
            return false;
        }
    }

    QIODevice::OpenMode flags;
    QString finalPath;
    if( isAppend ) {
        // Append to the old file
        flags = QIODeviceBase::Append;
        finalPath = mPath;

        // if the file exists and it's size is larger then maxSizeCount
        // cut the start of the file
        if( QFile::exists(finalPath) ) {
            QFileInfo fi(finalPath);
            if( static_cast<size_t>(fi.size()) > maxSizeCount ) {
                bool isOk = false;
                QByteArray content = SimTools::fileRead(finalPath, &isOk);
                if( !isOk) {
                    if( mIsUseQDebug ) {
                        qCritical() << "[LOG]Cannot read:" << finalPath;
                    }else {
                        printf("Error:[LOG]Cannot read:%s",finalPath.toLocal8Bit().data());
                    }
                    return false;
                }
                content = content.right(maxSizeCount);
                if( !SimTools::fileWrite(finalPath, content, true)) {
                    if( mIsUseQDebug ) {
                        qCritical() << "[LOG]Cannot overwrite:" << finalPath;
                    }else {
                        printf("Error:[LOG]Cannot overwrite:%s",finalPath.toLocal8Bit().data());
                    }
                }
            }
        }

    }else{
        // Create sequental new file
        flags = QIODeviceBase::WriteOnly;

        // Find last available file in the sequence
        QString firstFile = QString("%10.log");
        finalPath = firstFile;
        size_t i = 0;
        while(i < maxSizeCount && QFile::exists(finalPath)) {
            finalPath = QString("%1%2.log").arg(mPath).arg(i++);
        }

        if( i == maxSizeCount ) {
            // if count of the files exceeds max
            // remove first one and rename each file in the sequence

            if( !QFile::remove(firstFile) ) {
                if( mIsUseQDebug ) {
                    qCritical() << "[LOG]Cannot remove first:" << firstFile;
                }else {
                    printf("Error:[LOG]Cannot remove first:%s",firstFile.toLocal8Bit().data());
                }
                return false;
            }

            for(size_t i = 0; i < maxSizeCount; i ++) {
                QString currentFile = QString("%1%2.log").arg(mPath).arg(i);
                QString nextFile = QString("%1%2.log").arg(mPath).arg(i+1);
                if( !QFile::rename(nextFile, currentFile) ) {
                    if( mIsUseQDebug ) {
                        qCritical() << "[LOG]Cannot rename:" << nextFile << "to:" << currentFile;
                    }else {
                        printf("Error:[LOG]Cannot rename:%s to %s",nextFile.toLocal8Bit().data(), currentFile.toLocal8Bit().data());
                    }
                }
            }
        }
    }

    if( !mFile->open(flags) ){
        if( mIsUseQDebug ) {
            qCritical() << "[LOG]Error opening:" << finalPath;
        }else {
            printf("Error:[LOG]Error opening:%s",finalPath.toLocal8Bit().data());
        }
        return false;
    }

    mStream = new QTextStream(mFile);

    if( mIsUseQDebug ) {
        qDebug() << "[LOG] Created:" << finalPath;
    }else {
        printf("Debug:[LOG]Created:%s",finalPath.toLocal8Bit().data());
    }

    return true;
}



