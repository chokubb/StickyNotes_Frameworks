#include "PaperCrumpleAnimation.h"

#include <QDebug>
#include <QPainter>
#include <QString>

#include <algorithm>

PaperCrumpleAnimation::PaperCrumpleAnimation(
    const QRect& geometry,
    const QColor& color
)
    : QWidget(nullptr)
{
    setWindowFlags(
        Qt::Tool |
        Qt::FramelessWindowHint |
        Qt::WindowTransparentForInput |
        Qt::WindowDoesNotAcceptFocus
    );

    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_DeleteOnClose);
    setAttribute(Qt::WA_ShowWithoutActivating);
    setAttribute(Qt::WA_QuitOnClose, false);

    setGeometry(geometry);

    loadFrames(color);

    m_timer.setInterval(FrameInterval);
    m_timer.setTimerType(Qt::PreciseTimer);

    connect(
        &m_timer,
        &QTimer::timeout,
        this,
        &PaperCrumpleAnimation::advanceFrame
    );
}

void PaperCrumpleAnimation::play(
    const QRect& geometry,
    const QColor& color
)
{
    auto* animation =
        new PaperCrumpleAnimation(
            geometry,
            color
        );

    if (animation->m_frames.isEmpty())
    {
        delete animation;
        return;
    }

    animation->show();
    animation->raise();

    animation->m_timer.start();
}

void PaperCrumpleAnimation::loadFrames(
    const QColor& color
)
{
    static const QList<QImage> originalFrames =
        []()
        {
            QList<QImage> frames;

            for (int i = 1; i <= FrameCount; ++i)
            {
                const QString path =
                    QString(":/paper_crumple/crumple_%1.png")
                    .arg(i, 2, 10, QLatin1Char('0'));

                QImage image(path);

                if (image.isNull())
                {
                    qWarning()
                        << "Cannot load animation frame:"
                        << path;

                    return QList<QImage>{};
                }

                frames.append(
                    image.convertToFormat(
                        QImage::Format_ARGB32
                    )
                );
            }

            return frames;
        }();

    for (const QImage& original : originalFrames)
    {
        QImage image = original.copy();

        for (int y = 0; y < image.height(); ++y)
        {
            auto* pixels =
                reinterpret_cast<QRgb*>(
                    image.scanLine(y)
                    );

            for (int x = 0; x < image.width(); ++x)
            {
                const QRgb pixel = pixels[x];

                constexpr double shadowStrength = 0.25;

                const double brightness =
                    qGray(pixel) / 255.0;

                const double opacity =
                    qAlpha(pixel) / 255.0;

                // Reduce dark shading around transparent edges.
                const double edgeWeight =
                    opacity * opacity;

                const double shade =
                    1.0 - shadowStrength
                    * (1.0 - brightness)
                    * edgeWeight;

                pixels[x] = qRgba(
                    qRound(color.red() * shade),
                    qRound(color.green() * shade),
                    qRound(color.blue() * shade),
                    qAlpha(pixel)
                );
            }
        }

        m_frames.append(image);
    }
}

void PaperCrumpleAnimation::advanceFrame()
{
    ++m_frameIndex;

    if (m_frameIndex >= m_frames.size())
    {
        m_timer.stop();
        close();
        return;
    }

    update();
}

void PaperCrumpleAnimation::paintEvent(
    QPaintEvent*
)
{
    QPainter painter(this);

    painter.setCompositionMode(
        QPainter::CompositionMode_Source
    );

    painter.fillRect(
        rect(),
        Qt::transparent
    );

    painter.setCompositionMode(
        QPainter::CompositionMode_SourceOver
    );

    if (
        m_frameIndex < 0 ||
        m_frameIndex >= m_frames.size()
        )
    {
        return;
    }

    painter.setRenderHint(
        QPainter::SmoothPixmapTransform
    );

    const double progress =
        static_cast<double>(m_frameIndex) /
        (m_frames.size() - 1);

    const double squareSize =
        std::min(width(), height());

    constexpr double finalScale = 0.6;

    // Smooth transition instead of constant shrinking speed.
    const double easedProgress =
        progress * progress * (3.0 - 2.0 * progress);

    const double scale =
        1.0 - (1.0 - finalScale) * easedProgress;

    const double drawWidth =
        (width() +
            (squareSize - width()) * progress) * scale;

    const double drawHeight =
        (height() +
            (squareSize - height()) * progress) * scale;

    const QRectF target(
        (width() - drawWidth) / 2.0,
        (height() - drawHeight) / 2.0,
        drawWidth,
        drawHeight
    );

    const QRectF source(
        30,
        30,
        196,
        196
    );

    painter.drawImage(
        target,
        m_frames[m_frameIndex],
        source
    );
}