cmake_minimum_required(VERSION 3.16)

project(MemoDesktop LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt5 REQUIRED COMPONENTS Widgets LinguistTools)

set(APP_ICON_RESOURCE_FILES
    resources/resources.qrc
)

if (WIN32)
    list(APPEND APP_ICON_RESOURCE_FILES resources/app_icon.rc)
endif()

set(MEMO_DESKTOP_SOURCES
    src/main.cpp
    src/AppController.h
    src/AppController.cpp
    src/NoteTypes.h
    src/ThemeManager.h
    src/NoteRepository.h
    src/NoteRepository.cpp
    src/NoteWindow.h
    src/NoteWindow.cpp
    src/RecycleBinDialog.h
    src/RecycleBinDialog.cpp
    ${APP_ICON_RESOURCE_FILES}
)

set(MEMO_DESKTOP_TRANSLATABLE_SOURCES
    src/main.cpp
    src/AppController.h
    src/AppController.cpp
    src/NoteTypes.h
    src/ThemeManager.h
    src/NoteRepository.h
    src/NoteRepository.cpp
    src/NoteWindow.h
    src/NoteWindow.cpp
    src/RecycleBinDialog.h
    src/RecycleBinDialog.cpp
)

set(TRANSLATION_FILES
    translations/MemoDesktop_en.ts
    translations/MemoDesktop_zh_CN.ts
)

qt5_create_translation(QM_FILES
    ${MEMO_DESKTOP_TRANSLATABLE_SOURCES}
    ${TRANSLATION_FILES}
)

add_custom_target(translations ALL DEPENDS ${QM_FILES})

add_executable(MemoDesktop WIN32
    ${MEMO_DESKTOP_SOURCES}
)

add_dependencies(MemoDesktop translations)

target_link_libraries(MemoDesktop PRIVATE Qt5::Widgets)

add_custom_command(TARGET MemoDesktop POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:MemoDesktop>/translations"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${QM_FILES}
        "$<TARGET_FILE_DIR:MemoDesktop>/translations"
)

if (MSVC)
    target_compile_options(MemoDesktop PRIVATE /W4 /utf-8)
else()
    target_compile_options(MemoDesktop PRIVATE -Wall -Wextra -Wpedantic)
endif()
