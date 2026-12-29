cmake_minimum_required(VERSION 3.23)
project(ImuDesk LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.4 REQUIRED COMPONENTS Widgets Network PrintSupport)
add_subdirectory(third_party/qcustomplot)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
add_executable(imu_desk
    gui/main.cpp
    gui/panel.cpp gui/panel.hpp gui/panel.ui
    gui/imu_protocol.hpp
    gui/udpreceiver.cpp gui/udpreceiver.hpp
    gui/plot.cpp gui/plot.hpp
    gui/recorder.cpp gui/recorder.hpp
)
target_link_libraries(imu_desk PRIVATE Qt6::Widgets Qt6::Network qcustomplot)
set_target_properties(imu_desk PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/gui")
