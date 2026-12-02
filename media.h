#ifndef MEDIA_H
#define MEDIA_H

#include <QObject>

class QMediaPlayer;
class QAudioOutput;

class Media : public QObject
{
    Q_OBJECT

    QMediaPlayer* mPlayer = nullptr;
    QAudioOutput* mAudioOutput  = nullptr;
public:
    Media(QObject * parent);
    void setVolume(float v);
    bool playSound(const QString& path);
    bool playSoundRes(const QString& resPath) { return playSound(QString("://%1").arg(resPath)); }
};

#endif // MEDIA_H
