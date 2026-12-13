#pragma once

#include <wx/filename.h>
#include <wx/log.h>
#include <wx/sound.h>
#include <wx/stdpaths.h>

namespace SoundEffects
{
    inline void play(
        const wxString& fileName
    )
    {
        const wxFileName executable(
            wxStandardPaths::Get().GetExecutablePath()
        );

        const wxString path =
            executable.GetPath()
            + "/assets/sounds/"
            + fileName;

        if (!wxSound::Play(path, wxSOUND_ASYNC))
        {
            wxLogDebug(
                "Cannot play sound: %s",
                path
            );
        }
    }

    inline void playPeel()
    {
        play("peel.wav");
    }

    inline void playCrumple()
    {
        play("crumple.wav");
    }
}