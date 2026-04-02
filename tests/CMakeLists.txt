cmake_minimum_required(VERSION 3.22)

project(HuayanTests LANGUAGES CXX)

find_package(Qt6 REQUIRED COMPONENTS Test Core)

enable_testing()

add_subdirectory(qml)
