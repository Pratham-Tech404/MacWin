cmake_minimum_required(VERSION 3.24)
project(MacWinInspector VERSION 0.2.0 LANGUAGES CXX)

if(NOT WIN32)
    message(FATAL_ERROR "The MacWin native frontend currently targets Windows.")
endif()

include(CTest)
find_package(LibArchive CONFIG REQUIRED)
find_package(pugixml CONFIG REQUIRED)

add_executable(macwin-inspect src/main.cpp)
target_compile_features(macwin-inspect PRIVATE cxx_std_20)
target_link_libraries(macwin-inspect PRIVATE LibArchive::LibArchive pugixml::pugixml)

if(MSVC)
    target_compile_options(macwin-inspect PRIVATE /W4 /permissive- /EHsc)
else()
    target_compile_options(macwin-inspect PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(BUILD_TESTING)
    find_package(Python3 COMPONENTS Interpreter REQUIRED)
    add_test(
        NAME macwin-inspector-tests
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/../tests/test_inspector.py $<TARGET_FILE:macwin-inspect>
    )
endif()
