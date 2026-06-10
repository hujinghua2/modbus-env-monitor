cmake_minimum_required(VERSION 3.16)

project(Qt_Modbus_Project VERSION 0.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Quick Core Sql Charts Widgets)

add_subdirectory(src/3rdparty/libmodbus)

qt_standard_project_setup(REQUIRES 6.8)

qt_add_executable(appQt_Modbus_Project
    main.cpp
)

qt_add_qml_module(appQt_Modbus_Project
    URI Qt_Modbus_Project
    VERSION 1.0
    QML_FILES
        Main.qml
        pages/ConfigPage.qml
        pages/HomePage.qml
        pages/VideoPage.qml
    SOURCES
        appmanager.h appmanager.cpp
        logger.h logger.cpp
        modbustcpclient.h modbustcpclient.cpp
        config.h
        configloader.cpp
        modbusparser.h modbusparser.cpp
        databasemanager.h databasemanager.cpp
    IMPORTS
        QtCharts
        SOURCES sensorhandler.h sensorhandler.cpp
        RESOURCES src/background.png
)

# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
set_target_properties(appQt_Modbus_Project PROPERTIES
#    MACOSX_BUNDLE_GUI_IDENTIFIER com.example.appQt_Modbus_Project
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

target_link_libraries(appQt_Modbus_Project PRIVATE Qt6::Quick Qt6::Core Qt6::Sql Qt6::Charts Qt6::Widgets modbus)

include(GNUInstallDirs)
install(TARGETS appQt_Modbus_Project
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
