include(FetchContent)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
cmake_minimum_required(VERSION 3.15)
project(controllerdriver)

# set(CMAKE_C_FLAGS "-Wall -Wextra -O2")
set(CMAKE_C_FLAGS "-Wall -Wextra")
# set(CMAKE_CXX_FLAGS "-Wall -Wextra -O2")

add_subdirectory(libs/hidapi)
add_subdirectory(libs/libusb)
add_subdirectory(libs/inputtino)

include_directories(
    $(PROJECT_SOURCE_DIR)/include
    $(PROJECT_SOURCE_DIR)/libs/hidapi/hidapi
    $(PROJECT_SOURCE_DIR)/libs/libusb/libusb
    $(PROJECT_SOURCE_DIR)/libs/inputtino/include
)

add_executable(
    controllerdriver
    src/main.c
)

# FetchContent_Declare(
#     inputtino
#     GIT_REPOSITORY https://github.com/games-on-whales/inputtino.git
#     GIT_TAG stable)
# FetchContent_MakeAvailable(inputtino)

target_link_libraries(controllerdriver PUBLIC inputtino::libinputtino)
target_link_libraries(controllerdriver PRIVATE hidapi::hidapi usb-1.0)

