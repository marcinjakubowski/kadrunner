cmake_minimum_required(VERSION 3.22)
project(kadrunner VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

include(GNUInstallDirs)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Quick Qml Network)
find_package(KF6Runner REQUIRED)
find_package(KF6Config REQUIRED)
find_package(KF6CoreAddons REQUIRED)
find_package(KF6GlobalAccel REQUIRED)
find_package(LayerShellQt REQUIRED)

qt_add_executable(kadrunner
    src/main.cpp
    src/HistoryModel.h
    src/HistoryModel.cpp
    src/MergedResultsModel.h
    src/MergedResultsModel.cpp
    src/PluginManager.h
    src/PluginManager.cpp
    src/RunnerBridge.h
    src/RunnerBridge.cpp
    src/SingleInstance.h
    src/SingleInstance.cpp
    src/sdk/KadRunnerPlugin.h
)

target_include_directories(kadrunner PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

qt_policy(SET QTP0001 NEW)

set_source_files_properties(
    src/qml/Main.qml
    src/qml/SearchBar.qml
    src/qml/SettingsPanel.qml
    src/qml/ResultDelegate.qml
    PROPERTIES QT_RESOURCE_ALIAS ""
)
set_source_files_properties(src/qml/Main.qml PROPERTIES QT_RESOURCE_ALIAS Main.qml)
set_source_files_properties(src/qml/SearchBar.qml PROPERTIES QT_RESOURCE_ALIAS SearchBar.qml)
set_source_files_properties(src/qml/SettingsPanel.qml PROPERTIES QT_RESOURCE_ALIAS SettingsPanel.qml)
set_source_files_properties(src/qml/ResultDelegate.qml PROPERTIES QT_RESOURCE_ALIAS ResultDelegate.qml)

qt_add_qml_module(kadrunner
    URI KadRunner
    VERSION 1.0
    QML_FILES
        src/qml/Main.qml
        src/qml/SearchBar.qml
        src/qml/SettingsPanel.qml
        src/qml/ResultDelegate.qml
)

target_link_libraries(kadrunner PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Quick
    Qt6::Qml
    Qt6::Network
    KF6::Runner
    KF6::ConfigCore
    KF6::CoreAddons
    KF6::GlobalAccel
    LayerShellQt::Interface
)

add_subdirectory(plugins/sunmap)

install(TARGETS kadrunner
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(FILES data/kadrunner.desktop
    DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/applications
)
install(FILES icons/kadrunner.svg
    DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/scalable/apps
)
install(FILES data/kadrunner.service
    DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/systemd/user
)
