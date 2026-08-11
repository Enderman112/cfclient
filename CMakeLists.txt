cmake_minimum_required(VERSION 3.16)
project(cfclient VERSION 0.1 LANGUAGES CXX)

include(FetchContent)
FetchContent_Declare(qtkeychain
    GIT_REPOSITORY https://github.com/frankosterfeld/qtkeychain.git
    GIT_TAG 0.14.3)
set(BUILD_TESTING OFF)
set(BUILD_WITH_QT6 ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(qtkeychain)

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
    src/keychainstore.cpp
    src/keychainstore.h
    src/workerspage.cpp
    src/workerspage.h
    src/emailroutingpage.cpp
    src/emailroutingpage.h
)

if(TARGET Qt6::Keychain)
    target_link_libraries(cfclient PRIVATE Qt6::Keychain)
elseif(TARGET qt6keychain)
    set_target_properties(qt6keychain PROPERTIES INTERFACE_INCLUDE_DIRECTORIES "")
    target_include_directories(cfclient PRIVATE ${qtkeychain_SOURCE_DIR} ${qtkeychain_BINARY_DIR})
    target_link_libraries(cfclient PRIVATE qt6keychain)
elseif(TARGET qt5keychain)
    target_link_libraries(cfclient PRIVATE qt5keychain)
endif()

target_link_libraries(cfclient PRIVATE Qt6::Widgets Qt6::Network Qt6::Charts)
