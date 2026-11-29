cmake_minimum_required(VERSION 3.16)

project(NasdaqFH LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(NasdaqFH NasdaqITCH.cpp Book.cpp)
