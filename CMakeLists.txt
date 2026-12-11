cmake_minimum_required(VERSION 3.1...3.22)
project(id3v2lib VERSION 2.2)

include(GNUInstallDirs)

option(BUILD_SHARED_LIBS "Build shared libraries instead of static ones." OFF)
option(ID3V2LIB_BUILD_TESTS "Build the id3v2lib tests." OFF)
option(ID3V2LIB_BUILD_FUZZERS "Build the id3v2lib fuzzers. Requires clang." OFF)

add_subdirectory(src)
if(ID3V2LIB_BUILD_TESTS)
    enable_testing()
    add_subdirectory(test)
endif()
if(ID3V2LIB_BUILD_FUZZERS)
    add_subdirectory(fuzz)
endif()
