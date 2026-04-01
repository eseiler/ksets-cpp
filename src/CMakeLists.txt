# SPDX-FileCopyrightText: 2006-2026 Knut Reinert & Freie Universität Berlin
# SPDX-FileCopyrightText: 2016-2026 Knut Reinert & MPI für molekulare Genetik
# SPDX-License-Identifier: CC0-1.0

cmake_minimum_required (VERSION 3.25)

# An object library (without main) to be used in multiple targets.
# You can add more external include paths of other projects that are needed for your project.
add_library (ksets_lib STATIC data_utility.cpp ksets.cpp)
target_include_directories (ksets_lib PUBLIC "${ksets_SOURCE_DIR}/include")
target_link_libraries (ksets_lib PUBLIC seqan::hibf sharg::sharg)

target_compile_options (ksets_lib PUBLIC "-pedantic" "-Wall" "-Wextra")

option (ksets_WITH_WERROR "Report compiler warnings as errors." ON)

if (ksets_WITH_WERROR)
    target_compile_options (ksets_lib PUBLIC "-Werror")
    message (STATUS "Building tests with -Werror.")
endif ()

if ("${CMAKE_CXX_COMPILER_ID}" STREQUAL "GNU")
    # Disable warning about std::hardware_destructive_interference_size not being ABI-stable.
    if (CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL 12)
        target_compile_options (ksets_lib PUBLIC "-Wno-interference-size")
    endif ()

    # Warn about failed return value optimization.
    if (CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL 14)
        target_compile_options (ksets_lib PUBLIC "-Wnrvo")
    endif ()
endif ()

# Add the application.
add_executable (ksets main.cpp)
target_link_libraries (ksets PRIVATE ksets_lib)

add_executable (generate_icds generate_icds.cpp)
target_link_libraries (generate_icds PRIVATE ksets_lib)
