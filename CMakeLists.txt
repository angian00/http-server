cmake_minimum_required(VERSION 3.5.1)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

project(angian-http-server)


set(CMAKE_BUILD_TYPE Debug)

set(CMAKE_WARN_DEPRECATED OFF CACHE BOOL "" FORCE)
add_compile_definitions(_CRT_SECURE_NO_WARNINGS)


set(MAIN_SOURCES
    src/main.cpp
    src/socket_server.cpp
    src/http_parser.cpp
)

add_executable(${PROJECT_NAME} ${MAIN_SOURCES})
set_property(TARGET ${PROJECT_NAME} PROPERTY CXX_STANDARD 23)

include_directories(${PROJECT_NAME} PRIVATE include)

