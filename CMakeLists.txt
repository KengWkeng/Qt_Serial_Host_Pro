cmake_minimum_required(VERSION 3.19)
project(Qt_Serial_Host_Pro LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets SerialPort Network PrintSupport)

qt_standard_project_setup()

qt_add_executable(Qt_Serial_Host_Pro
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    qcustomplot.cpp
    qcustomplot.h
    serialmanager.cpp
    serialmanager.h
    jsonconfigparser.cpp
    jsonconfigparser.h
    dataframeparser.cpp
    dataframeparser.h
    hexvalidator.cpp
    hexvalidator.h
    plotmanager.cpp
    plotmanager.h
)

target_link_libraries(Qt_Serial_Host_Pro
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt::SerialPort
        Qt::Network
        Qt::PrintSupport
)

include(GNUInstallDirs)

install(TARGETS Qt_Serial_Host_Pro
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET Qt_Serial_Host_Pro
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
