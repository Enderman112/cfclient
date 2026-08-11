cmake_minimum_required(VERSION 3.16)
project(cfclient VERSION 0.1 LANGUAGES CXX)

if(EXISTS "/opt/homebrew/opt/qt6")
    set(CMAKE_PREFIX_PATH "/opt/homebrew/opt/qt6" ${CMAKE_PREFIX_PATH})
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network Charts)

qt_add_executable(cfclient
    src/main.cpp
    src/cfapi.cpp
    src/cfapi.h
    src/logindialog.cpp
    src/logindialog.h
    src/dnsrecorddialog.cpp
    src/dnsrecorddialog.h
    src/mainwindow.cpp
    src/mainwindow.h
    src/domainpage.cpp
    src/domainpage.h
    src/r2page.cpp
    src/r2page.h
    src/zerotrustpage.cpp
    src/zerotrustpage.h
    src/magicnetworkspage.cpp
    src/magicnetworkspage.h
    src/meshmapwidget.cpp
    src/meshmapwidget.h
)

target_link_libraries(cfclient PRIVATE Qt6::Widgets Qt6::Network Qt6::Charts)
