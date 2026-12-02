cmake_minimum_required(VERSION 3.24)
project(caramel_jetstream VERSION 0.1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Caramel CONFIG REQUIRED)

# Header-only library
add_library(caramel_jetstream INTERFACE)
target_include_directories(caramel_jetstream INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_link_libraries(caramel_jetstream INTERFACE Caramel::caramel)
add_library(Caramel::jetstream ALIAS caramel_jetstream)

# Tests
include(CTest)
if(BUILD_TESTING)
    enable_testing()
    add_executable(jetstream_unit tests/jetstream.cpp)
    target_link_libraries(jetstream_unit PRIVATE caramel_jetstream)
    target_compile_options(jetstream_unit PRIVATE -Wall -Wextra)
    add_test(NAME jetstream_unit COMMAND jetstream_unit)
endif()

# Install
install(TARGETS caramel_jetstream EXPORT CaramelJetstreamTargets)
install(DIRECTORY include/ DESTINATION include)
install(EXPORT CaramelJetstreamTargets
    NAMESPACE Caramel::
    DESTINATION lib/cmake/CaramelJetstream)
