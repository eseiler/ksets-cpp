# SPDX-FileCopyrightText: 2006-2025 Knut Reinert & Freie Universität Berlin
# SPDX-FileCopyrightText: 2016-2025 Knut Reinert & MPI für molekulare Genetik
# SPDX-License-Identifier: CC0-1.0

cmake_minimum_required (VERSION 3.25)

# An object library (without main) to be used in multiple targets.
# You can add more external include paths of other projects that are needed for your project.
add_library (ksets-cpp_lib STATIC fastq_conversion.cpp)
target_include_directories (ksets-cpp_lib PUBLIC "${ksets-cpp_SOURCE_DIR}/include")
target_link_libraries (ksets-cpp_lib PUBLIC seqan3::seqan3 sharg::sharg seqan::hibf
                                                    fmindex-collection::fmindex-collection
)

target_compile_options (ksets-cpp_lib PUBLIC "-pedantic" "-Wall" "-Wextra")

option (ksets-cpp_WITH_WERROR "Report compiler warnings as errors." ON)

if (ksets-cpp_WITH_WERROR)
    target_compile_options (ksets-cpp_lib PUBLIC "-Werror")
    message (STATUS "Building tests with -Werror.")
endif ()

if ("${CMAKE_CXX_COMPILER_ID}" STREQUAL "GNU")
    # Disable warning about std::hardware_destructive_interference_size not being ABI-stable.
    if (CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL 12)
        target_compile_options (ksets-cpp_lib PUBLIC "-Wno-interference-size")
    endif ()

    # Warn about failed return value optimization.
    if (CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL 14)
        target_compile_options (ksets-cpp_lib PUBLIC "-Wnrvo")
    endif ()
endif ()

# Add the application.
add_executable (ksets-cpp main.cpp)
target_link_libraries (ksets-cpp PRIVATE ksets-cpp_lib)
