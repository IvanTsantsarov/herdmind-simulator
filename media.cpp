#include <QMediaPlayer>
#include <QAudioOutput>
#include <QFile>

#include "media.h"


Media::Media(QObject *parent) : QObject(parent)
{
    mPlayer = new QMediaPlayer;
    mAudioOutput = new QAudioOutput;
    mPlayer->setAudioOutput(mAudioOutput);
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

    // QUrl::fromLocalFile("/Users/me/Music/coolsong.mp3")
    mPlayer->setSource(path);
    mPlayer->play();
    return true;
}


