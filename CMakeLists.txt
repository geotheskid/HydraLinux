cmake_minimum_required(VERSION 3.20)
project(HydraLinux VERSION 0.1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
find_package(Vulkan REQUIRED)
add_executable(hydralinux src/main.cpp src/vulkan_probe.cpp src/asset_inventory.cpp)
target_include_directories(hydralinux PRIVATE include)
target_link_libraries(hydralinux PRIVATE Vulkan::Vulkan)
target_compile_options(hydralinux PRIVATE
  $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic;-Wconversion;-Wshadow>
)
install(TARGETS hydralinux RUNTIME DESTINATION bin)
