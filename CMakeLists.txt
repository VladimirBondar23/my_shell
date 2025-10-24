cmake_minimum_required(VERSION 3.10)

project(BuildAShell)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# Add src/ directory
include_directories(src)

# Create executable from source files
add_executable(BuildAShell
    src/main.cpp
    src/shell.cpp
)

