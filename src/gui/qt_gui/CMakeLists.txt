# Qt-based GUI for MakoSlicer
cmake_minimum_required(VERSION 3.16)

# Find Qt6 (fallback to Qt5 if not available)
find_package(Qt6 QUIET COMPONENTS Core Widgets OpenGL)
if(NOT Qt6_FOUND)
    find_package(Qt5 REQUIRED COMPONENTS Core Widgets OpenGL)
    set(QT_VERSION_MAJOR 5)
else()
    set(QT_VERSION_MAJOR 6)
endif()

# Enable Qt MOC
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Qt GUI sources
set(GUI_SOURCES
    main_window.cpp
    main_window.h
    model_viewer.cpp
    model_viewer.h
    settings_panel.cpp
    settings_panel.h
    layer_preview.cpp
    layer_preview.h
    file_operations.cpp
    file_operations.h
)

# Qt UI files
set(GUI_UI_FILES
    main_window.ui
    settings_panel.ui
)

# Qt Resource files
set(GUI_RESOURCES
    resources.qrc
)

# Create the GUI executable
add_executable(mako-slicer-gui
    main.cpp
    ${GUI_SOURCES}
    ${GUI_UI_FILES}
    ${GUI_RESOURCES}
)

# Link Qt libraries
if(QT_VERSION_MAJOR EQUAL 6)
    target_link_libraries(mako-slicer-gui
        Qt6::Core
        Qt6::Widgets
        Qt6::OpenGL
    )
else()
    target_link_libraries(mako-slicer-gui
        Qt5::Core
        Qt5::Widgets
        Qt5::OpenGL
    )
endif()

# Link our core libraries
target_link_libraries(mako-slicer-gui
    mako_config
    mako_utils
    Threads::Threads
)

# Include our source directories
target_include_directories(mako-slicer-gui PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/src
)

# Set executable properties
set_target_properties(mako-slicer-gui PROPERTIES
    WIN32_EXECUTABLE TRUE
    OUTPUT_NAME "MakoSlicer"
)

# Installation
install(TARGETS mako-slicer-gui
    RUNTIME DESTINATION bin
)