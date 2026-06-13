cmake_minimum_required(VERSION 3.5.1)
project(smartirrigator VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt5 REQUIRED COMPONENTS Core Gui Qml Quick Bluetooth)

set(SRC_FILES
    backend/main.cpp
    backend/blecontroller.cpp
)

add_executable(${PROJECT_NAME} ${SRC_FILES})

target_link_libraries(${PROJECT_NAME}
    Qt5::Core
    Qt5::Gui
    Qt5::Qml
    Qt5::Quick
    Qt5::Bluetooth
)

# Installation
set(INSTALL_DIR "${CMAKE_INSTALL_PREFIX}")

install(TARGETS ${PROJECT_NAME} DESTINATION ${INSTALL_DIR})
install(DIRECTORY qml DESTINATION ${INSTALL_DIR})
install(DIRECTORY www DESTINATION ${INSTALL_DIR})
install(DIRECTORY assets DESTINATION ${INSTALL_DIR})
install(FILES manifest.json smartirrigator.desktop smartirrigator.apparmor DESTINATION ${INSTALL_DIR})
