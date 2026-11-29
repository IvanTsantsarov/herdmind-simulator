#include "animatedicons.h"


AnimatedIcons::AnimatedIcons(QObject *parent)
{

}

AnimatedIcons::AnimatedIcons(const QString &baseName, int count, QObject *parent) : QObject{parent}
{
    setup(baseName, count);
}

bool AnimatedIcons::setup(const QString &baseName, int count)
{
    mIcons.reserve(count);
    for( auto i = 0; i < count; i ++) {
        QString iconPath = QString("://%1-%2.svg").arg(baseName).arg(i);
        QIcon icon = QIcon(iconPath);
        if( icon.isNull() ) {
            return false;
        }
        mIcons.append( icon );
    }

    return true;
}

const QIcon &AnimatedIcons::update()
{
    if( mIndex >= mIcons.count()) {
        mIndex = 0;
    }

    return mIcons[mIndex++];
}

const QIcon &AnimatedIcons::icon(int index)
{
    Q_ASSERT(mIcons.count());

    if( index < 0 ) {
        index = 0;
    }else
    if( index >= mIcons.count() ) {
        index = mIcons.count() - 1;
    }

    return mIcons[index];
}
