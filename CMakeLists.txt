cmake_minimum_required(VERSION 3.16)

project(NasdaqFH LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Boost REQUIRED NO_MODULE)

add_executable(NasdaqFH src/NasdaqITCH.cpp src/Book.cpp)

target_link_libraries(NasdaqFH PRIVATE Boost::headers)
