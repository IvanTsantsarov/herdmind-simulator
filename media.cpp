#include <QMediaPlayer>
#include <QAudioOutput>
#include <QFile>
#include <QDebug>

#include "media.h"



Media::Media(QObject *parent) : QObject(parent)
{
    mPlayer = new QMediaPlayer;
    mAudioOutput = new QAudioOutput;
    mPlayer->setAudioOutput(mAudioOutput);
    setVolume(1.0f);

    connect( mPlayer, &QMediaPlayer::errorOccurred, this, [this] (QMediaPlayer::Error error, const QString &errorString) {
        qCritical() << errorString;
    });
}

void Media::setVolume(float v)
{
    mAudioOutput->setVolume(v);
}

bool Media::playSound(const QString &path)
{
    if( !QFile::exists(path)){
        return false;
    }

    QUrl url;
    if (path.startsWith(":/")) {
        url = QUrl("qrc" + path);
    } else {
        url = QUrl::fromLocalFile(path);
    }

    // QUrl::fromLocalFile("/Users/me/Music/coolsong.mp3")
    mPlayer->setSource(path);
    mPlayer->play();
    return true;
}


