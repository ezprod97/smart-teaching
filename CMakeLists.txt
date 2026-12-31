cmake_minimum_required(VERSION 3.14)
project(SmartTeaching CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if (NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
if (MSVC)
  add_compile_options(/W4 /utf-8)
else()
  add_compile_options(-Wall -Wextra)
endif()

add_library(teaching_core src/TeachingSystem.cpp src/Generator.cpp src/Storage.cpp src/Benchmark.cpp)
target_include_directories(teaching_core PUBLIC include src)

# JSON API of the web GUI (plain sockets, no third-party library)
add_library(teaching_server src/server/Json.cpp src/server/Http.cpp src/server/Api.cpp
            src/server/ApiRead.cpp src/server/ApiAdmin.cpp src/server/ApiTeaching.cpp)
target_link_libraries(teaching_server PUBLIC teaching_core)
if (WIN32)
  target_link_libraries(teaching_server PUBLIC ws2_32)
endif()

add_executable(smart_teaching src/main.cpp)
target_link_libraries(smart_teaching teaching_server)

enable_testing()
add_executable(unit_tests tests/test_main.cpp tests/test_server.cpp tests/test_api.cpp)
target_link_libraries(unit_tests teaching_server)
add_test(NAME unit_tests COMMAND unit_tests)
