cmake_minimum_required(VERSION 3.24)
project(omalearn VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(OMALEARN_BUILD_TESTS "Build the core tests" ON)
option(OMALEARN_BUILD_DESKTOP "Build the Qt 6 desktop app (apps/desktop)" OFF)
option(OMALEARN_BUILD_WEB "Build the core as WebAssembly for the web app (apps/web; needs emcmake, see apps/web/build)" OFF)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
elseif(MSVC)
  add_compile_options(/W4 /permissive-)
endif()

add_subdirectory(core)
add_subdirectory(apps/cli)

if(OMALEARN_BUILD_DESKTOP)
  add_subdirectory(apps/desktop)
endif()

if(OMALEARN_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
if(OMALEARN_BUILD_WEB)
  add_subdirectory(apps/web)
endif()
