cmake_minimum_required(VERSION 3.20)

project(LowEndDreamAlive LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(MSYS2_ROOT "C:/msys64/ucrt64")

add_executable(lowend_demo src/main.cpp)

add_executable(vulkan_probe src/vulkan_probe.cpp)
add_executable(window_probe src/window_probe.cpp)
add_executable(swapchain_probe src/swapchain_probe.cpp)
add_executable(clear_frame src/clear_frame.cpp)

foreach(target vulkan_probe window_probe swapchain_probe clear_frame)
    target_include_directories(${target} PRIVATE
        "${MSYS2_ROOT}/include"
    )

    target_link_libraries(${target} PRIVATE
        "${MSYS2_ROOT}/lib/libglfw3.dll.a"
        "${MSYS2_ROOT}/lib/libvulkan-1.dll.a"
    )
endforeach()

target_include_directories(clear_frame PRIVATE "${CMAKE_SOURCE_DIR}/include")
