cmake_minimum_required(VERSION 3.20)
project(HydraLinux VERSION 0.6.0 LANGUAGES CXX)

set(HYDRALINUX_BUILD_VERSION "${PROJECT_VERSION}" CACHE STRING "Version embedded in this HydraLinux build")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Vulkan REQUIRED)
find_package(SDL2 REQUIRED CONFIG)
find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2_TTF REQUIRED IMPORTED_TARGET SDL2_ttf)
find_package(CURL REQUIRED)
find_package(OpenSSL REQUIRED)
find_package(nlohmann_json REQUIRED)

add_executable(hydralinux
  src/main.cpp
  src/vulkan_probe.cpp
  src/asset_inventory.cpp
  src/window_test.cpp
  src/game_launcher.cpp
  src/launcher_ui.cpp
  src/updater.cpp
)
target_include_directories(hydralinux PRIVATE include)
target_link_libraries(hydralinux PRIVATE Vulkan::Vulkan SDL2::SDL2 PkgConfig::SDL2_TTF CURL::libcurl OpenSSL::Crypto nlohmann_json::nlohmann_json)
target_compile_definitions(hydralinux PRIVATE HYDRALINUX_VERSION="${HYDRALINUX_BUILD_VERSION}")
target_compile_options(hydralinux PRIVATE
  $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic;-Wconversion;-Wshadow>
)

include(CTest)
if(BUILD_TESTING)
  add_executable(asset_inventory_test
    tests/asset_inventory_test.cpp
    src/asset_inventory.cpp
  )
  target_include_directories(asset_inventory_test PRIVATE include)
  target_compile_options(asset_inventory_test PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic;-Wconversion;-Wshadow>
  )
  add_test(NAME asset_inventory COMMAND asset_inventory_test)
endif()
install(TARGETS hydralinux RUNTIME DESTINATION bin)
