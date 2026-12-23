cmake_minimum_required(VERSION 3.16)
project(avoice LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets Multimedia Network)
qt_standard_project_setup()

qt_add_executable(avoice main.cpp board.cpp)
target_link_libraries(avoice PRIVATE Qt6::Widgets Qt6::Multimedia Qt6::Network)

include(CTest)
if(BUILD_TESTING AND NOT ANDROID)
    add_executable(board_test board_test.cpp board.cpp)
    target_link_libraries(board_test PRIVATE Qt6::Core)
    add_test(NAME board_test COMMAND board_test)
endif()
