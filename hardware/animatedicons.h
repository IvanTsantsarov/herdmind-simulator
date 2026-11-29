#ifndef ANIMATEDICONS_H
#define ANIMATEDICONS_H

#include <QObject>
#include <QIcon>


// Animate icons
class AnimatedIcons : public QObject
{
    Q_OBJECT

    QVector<QIcon> mIcons;
    int mIndex = 0;
public:
    explicit AnimatedIcons(QObject *parent = nullptr);

    // Icon names must be in the form "name-0.svg, name-1.svg, name-2.svg"
    // where "name" is the baseName
    AnimatedIcons(const QString& baseName, int count, QObject *parent = nullptr);
    bool setup(const QString &baseName, int count);

    const QIcon& update();
    const QIcon& icon(int index);

signals:
};

#endif // ANIMATEDICONS_H
