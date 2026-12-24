cmake_minimum_required(VERSION 3.16)
project(EvidenceCustodyARM LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)
find_package(Qt6 REQUIRED COMPONENTS Widgets Sql)
qt_add_executable(EvidenceCustodyARM
    src/main.cpp src/databasemanager.cpp src/databasemanager.h)
target_link_libraries(EvidenceCustodyARM PRIVATE Qt6::Widgets Qt6::Sql)