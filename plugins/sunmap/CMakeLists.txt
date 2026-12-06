add_library(kadrunner_sunmap MODULE
    SunCalc.h
    SunCalc.cpp
    LocationDatabase.h
    LocationDatabase.cpp
    SunMapItem.h
    SunMapItem.cpp
    SunMapController.h
    SunMapController.cpp
    SunMapPlugin.h
    SunMapPlugin.cpp
    sunmap.qrc
)

set_target_properties(kadrunner_sunmap PROPERTIES
    AUTOMOC ON
    AUTORCC ON
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugins"
)

target_include_directories(kadrunner_sunmap PRIVATE
    "${CMAKE_SOURCE_DIR}/src/sdk"
)

target_link_libraries(kadrunner_sunmap PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Quick
    Qt6::Qml
)

install(TARGETS kadrunner_sunmap
    LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}/kadrunner/plugins"
)
