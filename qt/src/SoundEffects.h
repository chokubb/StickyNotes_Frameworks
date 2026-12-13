#pragma once

#include <QCoreApplication>
#include <QSoundEffect>
#include <QUrl>

namespace SoundEffects
{
    inline QSoundEffect* createEffect(
        const QString& path
    )
    {
        auto* effect = new QSoundEffect(
            QCoreApplication::instance()
        );

        effect->setSource(QUrl(path));
        effect->setLoopCount(1);
        effect->setVolume(1.0f);

        return effect;
    }

    inline QSoundEffect* peelEffect()
    {
        static auto* effect =
            createEffect("qrc:/sounds/peel.wav");

        return effect;
    }

    inline QSoundEffect* crumpleEffect()
    {
        static auto* effect =
            createEffect("qrc:/sounds/crumple.wav");

        return effect;
    }

    inline void initialize()
    {
        peelEffect();
        crumpleEffect();
    }

    inline void playPeel()
    {
        peelEffect()->stop();
        peelEffect()->play();
    }

    inline void playCrumple()
    {
        crumpleEffect()->stop();
        crumpleEffect()->play();
    }
}