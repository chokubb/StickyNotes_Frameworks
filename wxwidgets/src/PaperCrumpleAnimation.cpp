#include "PaperCrumpleAnimation.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include <wx/dcbuffer.h>
#include <wx/filename.h>
#include <wx/log.h>
#include <wx/region.h>
#include <wx/stdpaths.h>

#ifdef __WXMSW__
#include <wx/msw/wrapwin.h>
#endif

PaperCrumpleAnimation::PaperCrumpleAnimation(
    const wxRect& geometry,
    const wxColour& color
)
    : wxFrame(
        nullptr,
        wxID_ANY,
        "",
        geometry.GetPosition(),
        geometry.GetSize(),
        wxBORDER_NONE |
        wxFRAME_NO_TASKBAR |
        wxFRAME_TOOL_WINDOW
#ifndef __WXMSW__
        | wxFRAME_SHAPED
#endif
    ),
    m_originalGeometry(geometry),
    m_timer(this)
{
#ifdef __WXMSW__

    const HWND hwnd = GetHandle();

    const LONG_PTR style =
        ::GetWindowLongPtr(
            hwnd,
            GWL_EXSTYLE
        );

    ::SetWindowLongPtr(
        hwnd,
        GWL_EXSTYLE,
        style |
        WS_EX_LAYERED |
        WS_EX_TRANSPARENT |
        WS_EX_NOACTIVATE
    );

#else

    SetBackgroundStyle(wxBG_STYLE_PAINT);

    Bind(
        wxEVT_PAINT,
        &PaperCrumpleAnimation::onPaint,
        this
    );

#endif

    loadFrames(color);

    Bind(
        wxEVT_TIMER,
        &PaperCrumpleAnimation::advanceFrame,
        this,
        m_timer.GetId()
    );
}

void PaperCrumpleAnimation::play(
    const wxRect& geometry,
    const wxColour& color
)
{
    auto* animation =
        new PaperCrumpleAnimation(
            geometry,
            color
        );

    if (animation->m_frames.empty())
    {
        animation->Destroy();
        return;
    }

    if (!animation->renderFrame())
    {
        animation->Destroy();
        return;
    }

    animation->ShowWithoutActivating();

#ifndef __WXMSW__
    if (!animation->renderFrame())
    {
        animation->Destroy();
        return;
    }
#endif

    animation->m_timer.Start(FrameInterval);
}

void PaperCrumpleAnimation::loadFrames(
    const wxColour& color
)
{
    static const std::vector<wxImage> originalFrames =
        []()
        {
            std::vector<wxImage> frames;

            const wxFileName executable(
                wxStandardPaths::Get().GetExecutablePath()
            );

            const wxString directory =
                executable.GetPath()
                + "/assets/paper_crumple/frames/";

            for (int i = 1; i <= FrameCount; ++i)
            {
                const wxString path =
                    directory +
                    wxString::Format(
                        "crumple_%02d.png",
                        i
                    );

                wxImage image;

                if (!image.LoadFile(path, wxBITMAP_TYPE_PNG))
                {
                    wxLogDebug(
                        "Cannot load animation frame: %s",
                        path
                    );

                    return std::vector<wxImage>{};
                }

                if (!image.HasAlpha())
                {
                    image.InitAlpha();
                }

                frames.push_back(image);
            }

            return frames;
        }();

    for (const wxImage& original : originalFrames)
    {
        wxImage image = original.Copy();

        unsigned char* pixels =
            image.GetData();

        const unsigned char* alpha =
            image.GetAlpha();

        const int pixelCount =
            image.GetWidth() *
            image.GetHeight();

        for (int i = 0; i < pixelCount; ++i)
        {
            const int index = i * 3;

            const int grayscale =
                (
                    pixels[index] * 11 +
                    pixels[index + 1] * 16 +
                    pixels[index + 2] * 5
                    ) / 32;

            const double brightness =
                grayscale / 255.0;

            const double opacity =
                alpha[i] / 255.0;

            // Reduce dark shading around transparent edges.
            const double edgeWeight =
                opacity * opacity;

            const double shade =
                1.0 - ShadowStrength
                * (1.0 - brightness)
                * edgeWeight;

            pixels[index] =
                static_cast<unsigned char>(
                    std::lround(color.Red() * shade)
                    );

            pixels[index + 1] =
                static_cast<unsigned char>(
                    std::lround(color.Green() * shade)
                    );

            pixels[index + 2] =
                static_cast<unsigned char>(
                    std::lround(color.Blue() * shade)
                    );
        }

        // Use the same source rectangle as the Qt version.
        m_frames.push_back(
            image.GetSubImage(
                wxRect(30, 30, 196, 196)
            )
        );
    }
}

bool PaperCrumpleAnimation::renderFrame()
{
    if (
        m_frameIndex < 0 ||
        m_frameIndex >= static_cast<int>(m_frames.size())
        )
    {
        return false;
    }

    const int width =
        m_originalGeometry.GetWidth();

    const int height =
        m_originalGeometry.GetHeight();

    const double progress =
        static_cast<double>(m_frameIndex) /
        (m_frames.size() - 1);

    const double squareSize =
        (std::min)(width, height);

    // Smoothstep easing.
    const double easedProgress =
        progress * progress *
        (3.0 - 2.0 * progress);

    const double scale =
        1.0 - (1.0 - FinalScale) * easedProgress;

    // Gradually transform rectangular notes into squares
    // while reducing their overall size.
    const int drawWidth =
        (std::max)(
            1,
            static_cast<int>(
                std::lround(
                    (width +
                        (squareSize - width) * progress)
                    * scale
                )
                )
            );

    const int drawHeight =
        (std::max)(
            1,
            static_cast<int>(
                std::lround(
                    (height +
                        (squareSize - height) * progress)
                    * scale
                )
                )
            );

    const int drawX =
        (width - drawWidth) / 2;

    const int drawY =
        (height - drawHeight) / 2;

    const wxImage image =
        m_frames[m_frameIndex].Scale(
            drawWidth,
            drawHeight,
            wxIMAGE_QUALITY_HIGH
        );

    if (!image.IsOk() || !image.HasAlpha())
    {
        return false;
    }

#ifdef __WXMSW__

    // Create a transparent 32-bit drawing surface.
    BITMAPINFO bitmapInfo{};

    bitmapInfo.bmiHeader.biSize =
        sizeof(BITMAPINFOHEADER);

    bitmapInfo.bmiHeader.biWidth =
        width;

    bitmapInfo.bmiHeader.biHeight =
        -height;

    bitmapInfo.bmiHeader.biPlanes = 1;
    bitmapInfo.bmiHeader.biBitCount = 32;
    bitmapInfo.bmiHeader.biCompression = BI_RGB;

    HDC memoryDC =
        ::CreateCompatibleDC(nullptr);

    if (!memoryDC)
    {
        return false;
    }

    void* bitmapPixels = nullptr;

    HBITMAP bitmap =
        ::CreateDIBSection(
            memoryDC,
            &bitmapInfo,
            DIB_RGB_COLORS,
            &bitmapPixels,
            nullptr,
            0
        );

    if (!bitmap || !bitmapPixels)
    {
        if (bitmap)
        {
            ::DeleteObject(bitmap);
        }

        ::DeleteDC(memoryDC);
        return false;
    }

    auto* destination =
        static_cast<unsigned char*>(bitmapPixels);

    // Everything outside the current paper shape
    // remains fully transparent.
    std::memset(
        destination,
        0,
        static_cast<std::size_t>(width) *
        height * 4
    );

    const unsigned char* source =
        image.GetData();

    const unsigned char* alpha =
        image.GetAlpha();

    // Windows layered windows require premultiplied
    // alpha in BGRA channel order.
    for (int y = 0; y < drawHeight; ++y)
    {
        for (int x = 0; x < drawWidth; ++x)
        {
            const int sourceIndex =
                y * drawWidth + x;

            const int destinationIndex =
                (
                    (drawY + y) * width +
                    drawX + x
                    ) * 4;

            const int a =
                alpha[sourceIndex];

            destination[destinationIndex] =
                static_cast<unsigned char>(
                    (source[sourceIndex * 3 + 2]
                        * a + 127) / 255
                    );

            destination[destinationIndex + 1] =
                static_cast<unsigned char>(
                    (source[sourceIndex * 3 + 1]
                        * a + 127) / 255
                    );

            destination[destinationIndex + 2] =
                static_cast<unsigned char>(
                    (source[sourceIndex * 3]
                        * a + 127) / 255
                    );

            destination[destinationIndex + 3] =
                static_cast<unsigned char>(a);
        }
    }

    const HGDIOBJ previousBitmap =
        ::SelectObject(memoryDC, bitmap);

    POINT sourcePosition{ 0, 0 };

    SIZE windowSize{
        width,
        height
    };

    BLENDFUNCTION blend{};

    blend.BlendOp = AC_SRC_OVER;
    blend.SourceConstantAlpha = 255;
    blend.AlphaFormat = AC_SRC_ALPHA;

    const BOOL result =
        ::UpdateLayeredWindow(
            GetHandle(),
            nullptr,
            nullptr,
            &windowSize,
            memoryDC,
            &sourcePosition,
            0,
            &blend,
            ULW_ALPHA
        );

    ::SelectObject(
        memoryDC,
        previousBitmap
    );

    ::DeleteObject(bitmap);
    ::DeleteDC(memoryDC);

    if (!result)
    {
        wxLogDebug(
            "Failed to render paper crumple frame."
        );
    }

    return result != FALSE;

#else

    // Portable shaped-window fallback for other platforms.
    wxRegion shape;

    const unsigned char* alpha =
        image.GetAlpha();

    for (int y = 0; y < drawHeight; ++y)
    {
        int x = 0;

        while (x < drawWidth)
        {
            while (
                x < drawWidth &&
                alpha[y * drawWidth + x] < 128
                )
            {
                ++x;
            }

            const int start = x;

            while (
                x < drawWidth &&
                alpha[y * drawWidth + x] >= 128
                )
            {
                ++x;
            }

            if (x > start)
            {
                shape.Union(
                    drawX + start,
                    drawY + y,
                    x - start,
                    1
                );
            }
        }
    }

    if (shape.IsEmpty())
    {
        return false;
    }

    m_bitmap = wxBitmap(image);

    m_drawPosition =
        wxPoint(drawX, drawY);

    SetShape(shape);

    Refresh(false);

    return true;

#endif
}

void PaperCrumpleAnimation::advanceFrame(
    wxTimerEvent&
)
{
    ++m_frameIndex;

    if (
        m_frameIndex >=
        static_cast<int>(m_frames.size()) ||
        !renderFrame()
        )
    {
        m_timer.Stop();

        Hide();
        Destroy();
    }
}

#ifndef __WXMSW__

void PaperCrumpleAnimation::onPaint(
    wxPaintEvent&
)
{
    wxAutoBufferedPaintDC dc(this);

    dc.Clear();

    if (m_bitmap.IsOk())
    {
        dc.DrawBitmap(
            m_bitmap,
            m_drawPosition.x,
            m_drawPosition.y,
            true
        );
    }
}

#endif