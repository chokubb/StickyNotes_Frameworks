find_package(Qt6 REQUIRED COMPONENTS Widgets)

qt_standard_project_setup()

qt_add_executable(StickyNotesQt
    src/main.cpp

    src/StickyNote.cpp
    src/StickyNote.h

    src/NoteManager.cpp
    src/NoteManager.h

    src/LauncherWindow.cpp
    src/LauncherWindow.h

    src/PaperCrumpleAnimation.cpp
    src/PaperCrumpleAnimation.h
)

set(PAPER_CRUMPLE_FRAME_DIR
    "${CMAKE_CURRENT_SOURCE_DIR}/../assets/paper_crumple/frames"
)

set(PAPER_CRUMPLE_FRAMES)

foreach(index RANGE 1 16)
    if(index LESS 10)
        set(frame_number "0${index}")
    else()
        set(frame_number "${index}")
    endif()

    list(APPEND PAPER_CRUMPLE_FRAMES
        "${PAPER_CRUMPLE_FRAME_DIR}/crumple_${frame_number}.png"
    )
endforeach()

qt_add_resources(StickyNotesQt
    "paper_crumple"
    PREFIX "/paper_crumple"
    BASE "${PAPER_CRUMPLE_FRAME_DIR}"
    FILES ${PAPER_CRUMPLE_FRAMES}
)

target_link_libraries(StickyNotesQt
    PRIVATE
        Qt6::Widgets
)

set_target_properties(StickyNotesQt PROPERTIES
    WIN32_EXECUTABLE TRUE
)