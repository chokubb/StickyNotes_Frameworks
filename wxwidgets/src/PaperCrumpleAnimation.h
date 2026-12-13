#pragma once

#include <vector>

#include <wx/bitmap.h>
#include <wx/colour.h>
#include <wx/frame.h>
#include <wx/image.h>
#include <wx/timer.h>

class PaperCrumpleAnimation : public wxFrame
{
public:
    static void play(
        const wxRect& geometry,
        const wxColour& color
    );

private:
    PaperCrumpleAnimation(
        const wxRect& geometry,
        const wxColour& color
    );

    void loadFrames(const wxColour& color);

    bool renderFrame();

    void advanceFrame(wxTimerEvent& event);

#ifndef __WXMSW__
    void onPaint(wxPaintEvent& event);

    wxBitmap m_bitmap;
    wxPoint m_drawPosition;
#endif

    wxRect m_originalGeometry;

    std::vector<wxImage> m_frames;

    wxTimer m_timer;

    int m_frameIndex = 0;

    static constexpr int FrameCount = 16;
    static constexpr int FrameInterval = 33;

    static constexpr double ShadowStrength = 0.25;
    static constexpr double FinalScale = 0.6;
};