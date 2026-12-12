#include <QMediaPlayer>
#include <QAudioOutput>
#include <QAudioDevice>
#include <QMediaDevices>
#include <QFile>
#include <QDebug>

#include "media.h"



Media::Media(QObject *parent) : QObject(parent)
{
    mPlayer = new QMediaPlayer;
    mAudioOutput = new QAudioOutput;
    mPlayer->setAudioOutput(mAudioOutput);
    setVolume(1.0f);

    qDebug() << "Default audio device:" << QMediaDevices::defaultAudioOutput().description();
    qDebug() << "Available outputs:" << QMediaDevices::audioOutputs().size();

//    connect(mPlayer, &QMediaPlayer::mediaStatusChanged, this, [](QMediaPlayer::MediaStatus status) {
//        qInfo() << "Multimedia status:" << status;
//    });

    connect( mPlayer, &QMediaPlayer::errorOccurred, this, [] (QMediaPlayer::Error error, const QString &errorString) {
        qCritical() << errorString;
    });
}

void Media::setVolume(float v)
{
    mAudioOutput->setVolume(v);
}

bool Media::playSound(const QString &path)
{
    QUrl url;
    if (path.startsWith(":/")) {
        // url = QUrl("qrc" + path);
        QString newPath = path;
        newPath.replace(":/", "../../res/");
        url = QUrl::fromLocalFile(newPath);
    } else {
        url = QUrl::fromLocalFile(path);
    }

    if( !QFile::exists(url.toLocalFile())){
        qWarning() << "Media::playSound cannot find" << path;
        return false;
    }

//    qDebug() << "Media::playSound playing:" << url;

    mPlayer->setSource(url);
    mPlayer->play();

//    qDebug() << "Audio outputs count:" << QMediaDevices::audioOutputs().size();
//    qDebug() << "Default output:" << QMediaDevices::defaultAudioOutput().description();

    connect(mPlayer, &QMediaPlayer::playbackStateChanged, this, [](QMediaPlayer::PlaybackState state) {
        // qDebug() << "Playback state:" << state;
    });

    return true;
}


