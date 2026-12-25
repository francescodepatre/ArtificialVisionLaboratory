cmake_minimum_required(VERSION 3.6)
project(simple)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenCV REQUIRED COMPONENTS
    core
    imgproc
    imgcodecs
    highgui
    plot
)

add_executable(simple simple.cpp)

target_include_directories(simple PRIVATE ${OpenCV_INCLUDE_DIRS})

target_link_libraries(simple PRIVATE ${OpenCV_LIBS})

target_compile_options(simple PRIVATE -Wall -g)

install(TARGETS simple RUNTIME DESTINATION bin)