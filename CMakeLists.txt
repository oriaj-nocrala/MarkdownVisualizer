cmake_minimum_required(VERSION 3.16)

project(MarkdownVisualizer VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets WebEngineWidgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets WebEngineWidgets)

# --- Autogeneración de Ayuda ---
add_custom_command(
    OUTPUT ${CMAKE_CURRENT_SOURCE_DIR}/HELP.md
    COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/generate_help.py
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/mainwindow.cpp
    COMMENT "Generando HELP.md desde el código fuente..."
)
add_custom_target(GenerateHelp ALL DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/HELP.md)

set(PROJECT_SOURCES
        main.cpp
        mainwindow.cpp
        mainwindow.h
        mainwindow.ui
        directorysortproxymodel.h
        directorysortproxymodel.cpp
        resources.qrc
)

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(MarkdownVisualizer
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
    )
    add_dependencies(MarkdownVisualizer GenerateHelp)
else()
    if(ANDROID)
        add_library(MarkdownVisualizer SHARED
            ${PROJECT_SOURCES}
        )
    else()
        add_executable(MarkdownVisualizer
            ${PROJECT_SOURCES}
        )
    endif()
    add_dependencies(MarkdownVisualizer GenerateHelp)
endif()

target_link_libraries(MarkdownVisualizer PRIVATE Qt${QT_VERSION_MAJOR}::Widgets Qt${QT_VERSION_MAJOR}::WebEngineWidgets)

if(${QT_VERSION} VERSION_LESS 6.1.0)
  set(BUNDLE_ID_OPTION MACOSX_BUNDLE_GUI_IDENTIFIER com.example.MarkdownVisualizer)
endif()
set_target_properties(MarkdownVisualizer PROPERTIES
    ${BUNDLE_ID_OPTION}
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)
install(TARGETS MarkdownVisualizer
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(MarkdownVisualizer)
endif()