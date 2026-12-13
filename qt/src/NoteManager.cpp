#include "NoteManager.h"
#include "StickyNote.h"
#include "SoundEffects.h"

#include <QCursor>
#include <QGuiApplication>
#include <QScreen>
#include <QRandomGenerator>
#include <QSettings>

#include <algorithm>
#include <cmath>

NoteManager::NoteManager(QObject* parent)
    : QObject(parent)
{}

void NoteManager::createNote()
{
    const QPoint cursorPosition = QCursor::pos();

    const int offset = (m_noteCounter % 6) * 24;

    constexpr int noteWidth = 320;
    constexpr int noteHeight = 320;
    constexpr int margin = 20;

    QScreen* screen =
        QGuiApplication::screenAt(cursorPosition);

    if (screen == nullptr)
    {
        screen = QGuiApplication::primaryScreen();
    }

    if (screen == nullptr)
    {
        return;
    }

    const QRect area =
        screen->availableGeometry();

    int x =
        cursorPosition.x() + margin + offset;

    int y =
        cursorPosition.y() + margin + offset;

    const int areaRight =
        area.left() + area.width();

    const int areaBottom =
        area.top() + area.height();

    // Place the note to the left if there
    // is not enough space on the right.
    if (x + noteWidth > areaRight)
    {
        x =
            cursorPosition.x()
            - noteWidth
            - margin
            - offset;
    }

    // Place the note above if there
    // is not enough space below.
    if (y + noteHeight > areaBottom)
    {
        y =
            cursorPosition.y()
            - noteHeight
            - margin
            - offset;
    }

    const int maxX =
        std::max(
            area.left(),
            areaRight - noteWidth
        );

    const int maxY =
        std::max(
            area.top(),
            areaBottom - noteHeight
        );

    x = std::clamp(x, area.left(), maxX);
    y = std::clamp(y, area.top(), maxY);

    createNoteAt(QPoint(x, y));
}

StickyNote* NoteManager::createNoteAt(
    const QPoint& position
)
{
    removeDeletedNotes();

    auto* note = new StickyNote();

    const auto palette = generatePalette();

    note->setColors(
        palette.first,
        palette.second
    );

    note->move(position);

    m_notes.append(note);

    note->show();
    note->raise();

    ++m_noteCounter;

    SoundEffects::playPeel();

    return note;
}
void NoteManager::saveNotes()
{
    removeDeletedNotes();

    QSettings settings;

    settings.remove("notes");

    settings.beginWriteArray("notes");

    int index = 0;

    for (const QPointer<StickyNote>& note : m_notes)
    {
        if (note.isNull())
        {
            continue;
        }

        settings.setArrayIndex(index);

        settings.setValue("text", note->text());

        settings.setValue("x", note->x());
        settings.setValue("y", note->y());

        settings.setValue("width", note->width());
        settings.setValue("height", note->height());

        settings.setValue(
            "backgroundColor",
            note->backgroundColor().name()
        );

        settings.setValue(
            "textColor",
            note->textColor().name()
        );

        ++index;
    }

    settings.endArray();
    settings.sync();
}

void NoteManager::loadNotes()
{
    QSettings settings;

    const int count = settings.beginReadArray("notes");

    for (int i = 0; i < count; ++i)
    {
        settings.setArrayIndex(i);

        auto* note = new StickyNote();

        const QString text =
            settings.value("text").toString();

        const int x =
            settings.value("x", 100).toInt();

        const int y =
            settings.value("y", 100).toInt();

        const int width =
            settings.value("width", 320).toInt();

        const int height =
            settings.value("height", 320).toInt();

        const QColor backgroundColor(
            settings.value(
                "backgroundColor",
                "#FFF2A8"
            ).toString()
        );

        const QColor textColor(
            settings.value(
                "textColor",
                "#2B2B2B"
            ).toString()
        );

        note->setText(text);

        note->setColors(
            backgroundColor,
            textColor
        );

        note->resize(width, height);
        note->move(x, y);

        m_notes.append(note);

        note->show();

        ++m_noteCounter;

        const int loadedHue =
            backgroundColor.toHsl().hue();

        if (loadedHue >= 0)
        {
            m_lastHue = loadedHue;
        }
    }

    settings.endArray();
}

void NoteManager::removeDeletedNotes()
{
    m_notes.removeIf(
        [](const QPointer<StickyNote>& note)
        {
            return note.isNull();
        }
    );
}

QPair<QColor, QColor> NoteManager::generatePalette()
{
    constexpr int minimumHueDifference = 40;

    int hue = 0;

    do
    {
        hue = QRandomGenerator::global()->bounded(360);

        if (m_lastHue < 0)
        {
            break;
        }

        int difference = std::abs(hue - m_lastHue);

        difference = std::min(
            difference,
            360 - difference
        );

        if (difference >= minimumHueDifference)
        {
            break;
        }

    } while (true);

    m_lastHue = hue;

    const int saturation =
        QRandomGenerator::global()->bounded(90, 141);

    const int lightness =
        QRandomGenerator::global()->bounded(210, 231);

    const QColor background =
        QColor::fromHsl(
            hue,
            saturation,
            lightness
        );

    QColor text =
        QColor::fromHsl(
            hue,
            95,
            55
        );

    if (contrastRatio(background, text) < 4.5)
    {
        text = QColor("#2B2B2B");
    }

    return { background, text };
}

double NoteManager::contrastRatio(
    const QColor& first,
    const QColor& second
) const
{
    auto relativeLuminance =
        [](const QColor& color)
        {
            auto linearize =
                [](double value)
                {
                    value /= 255.0;

                    if (value <= 0.04045)
                    {
                        return value / 12.92;
                    }

                    return std::pow(
                        (value + 0.055) / 1.055,
                        2.4
                    );
                };

            const double red =
                linearize(color.red());

            const double green =
                linearize(color.green());

            const double blue =
                linearize(color.blue());

            return
                0.2126 * red +
                0.7152 * green +
                0.0722 * blue;
        };

    const double firstLuminance =
        relativeLuminance(first);

    const double secondLuminance =
        relativeLuminance(second);

    const double lighter =
        std::max(
            firstLuminance,
            secondLuminance
        );

    const double darker =
        std::min(
            firstLuminance,
            secondLuminance
        );

    return
        (lighter + 0.05) /
        (darker + 0.05);
}