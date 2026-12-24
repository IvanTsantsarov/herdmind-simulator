#include <QFile>
#include <QDir>
#include <QDebug>
#include <QFileInfo>
#include <QTextStream>
#include "log.h"
#include "simtools.h"

Log::Log(const QString& name, bool sendToInfo, bool useQDebug, QObject *parent)
    : QObject{parent}, mName{name}, mIsSendToInfo(sendToInfo), mIsUseQDebug(useQDebug)
{

}

Log::~Log()
{
    clear();
}

void Log::clear()
{
    if(mStream) {
        delete mStream;
        mStream = nullptr;
    }

    if( mFile ) {
        delete mFile;
        mFile = nullptr;
    }

}

QString Log::makePath(int suffix)
{
    if( suffix < 0 ) {
        return QString("%1/%2.log").arg(LOG_DIR).arg(mName);
    }
    return QString("%1/%2_%3.log").arg(LOG_DIR).arg(mName).arg(suffix);
}


bool Log::create(bool isAppend, size_t maxSizeCount)
{
    // Log should be created only once
    clear();

    QDir dir = QDir::current();

    if( !dir.exists(LOG_DIR) ) {
        if( !dir.mkdir(LOG_DIR))
        {
            if( mIsUseQDebug ) {
                qCritical() << "[LOG]Cannot create dir:" << dir.path();
            }else {
                printf("Error:[LOG]Cannot create dir:%s\n",dir.path().toLocal8Bit().data());
            }
            return false;
        }
    }

    QIODevice::OpenMode flags;
    QString finalPath;
    qint64 fileSize = 0;
    if( isAppend ) {
        // Append to the old file
        flags = QIODeviceBase::Append;
        finalPath = makePath();

        // if the file exists and it's size is larger then maxSizeCount
        // cut the start of the file
        if( QFile::exists(finalPath) ) {
            QFileInfo fi(finalPath);
            fileSize = fi.size();
            if( static_cast<size_t>(fileSize) > maxSizeCount ) {
                bool isOk = false;
                QByteArray content = SimTools::fileRead(finalPath, &isOk);
                if( !isOk) {
                    if( mIsUseQDebug ) {
                        qCritical() << "[LOG]Cannot read:" << finalPath;
                    }else {
                        printf("Error:[LOG]Cannot read:%s\n",finalPath.toLocal8Bit().data());
                    }
                    return false;
                }
                content = content.right(maxSizeCount);
                if( !SimTools::fileWrite(finalPath, content, true)) {
                    if( mIsUseQDebug ) {
                        qCritical() << "[LOG]Cannot overwrite:" << finalPath;
                    }else {
                        printf("Error:[LOG]Cannot overwrite:%s\n",finalPath.toLocal8Bit().data());
                    }
                }
            }
        }

    }else{
        // Create sequental new file
        flags = QIODeviceBase::WriteOnly;

        // Find last available file in the sequence
        size_t lastIndex = maxSizeCount;
        for(size_t i = 0; i < maxSizeCount; i++ ) {
            finalPath = makePath(i);
            if( !QFile::exists(finalPath) ) {
                lastIndex = i;
                break;
            }
        }

        if( lastIndex == maxSizeCount ) {
            // if count of the files exceeds max
            // remove first one and rename each file in the sequence

            QString firstFile = makePath(0);
            if( !QFile::remove(firstFile) ) {
                if( mIsUseQDebug ) {
                    qCritical() << "[LOG]Cannot remove first:" << firstFile;
                }else {
                    printf("Error:[LOG]Cannot remove first:%s\n",firstFile.toLocal8Bit().data());
                }
                return false;
            }

            for(size_t i = 0; i < (maxSizeCount-1); i ++) {
                QString currentFile = makePath(i);
                QString nextFile = makePath(i+1);
                if( !QFile::rename(nextFile, currentFile) ) {
                    if( mIsUseQDebug ) {
                        qCritical() << "[LOG]Cannot rename:" << nextFile << "to:" << currentFile;
                    }else {
                        printf("Error:[LOG]Cannot rename:%s to %s\n",nextFile.toLocal8Bit().data(), currentFile.toLocal8Bit().data());
                    }
                }
            }
        }
    }

    mFile = new QFile(finalPath);

    if( !mFile->open(flags) ){
        if( mIsUseQDebug ) {
            qCritical() << "[LOG]Error opening:" << finalPath;
        }else {
            printf("Error:[LOG]Error opening:%s\n",finalPath.toLocal8Bit().data());
        }
        return false;
    }

    mStream = new QTextStream(mFile);

    if( isAppend && fileSize ) {
        // add new line in the begining of the file if it's not empty
        *mStream << '\n';
    }

    if( mIsUseQDebug ) {
        qDebug() << "[LOG] Created:" << finalPath;
    }else {
        printf("Debug:[LOG]Created:%s\n",finalPath.toLocal8Bit().data());
    }

    return true;
}



