#include <QApplication>
#include <QCoreApplication>

#include "LauncherWindow.h"
#include "NoteManager.h"
#include "SoundEffects.h"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setQuitOnLastWindowClosed(false);

    QCoreApplication::setOrganizationName(
        "StickyNotesFrameworkComparison"
    );

    QCoreApplication::setApplicationName(
        "StickyNotesQt"
    );

    SoundEffects::initialize();

    NoteManager noteManager;

    noteManager.loadNotes();

    QObject::connect(
        &app,
        &QCoreApplication::aboutToQuit,
        &noteManager,
        &NoteManager::saveNotes
    );

    LauncherWindow launcher(&noteManager);
    launcher.show();

    return app.exec();
}