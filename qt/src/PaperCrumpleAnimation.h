#pragma once

#include <QColor>
#include <QImage>
#include <QList>
#include <QRect>
#include <QTimer>
#include <QWidget>

class QPaintEvent;

class PaperCrumpleAnimation : public QWidget
{
public:
    static void play(
        const QRect& geometry,
        const QColor& color
    );

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    PaperCrumpleAnimation(
        const QRect& geometry,
        const QColor& color
    );

    void loadFrames(const QColor& color);
    void advanceFrame();

    QList<QImage> m_frames;
    QTimer m_timer;

    int m_frameIndex = 0;

    static constexpr int FrameCount = 16;
    static constexpr int FrameInterval = 33;
};