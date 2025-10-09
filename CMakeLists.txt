cmake_minimum_required(VERSION 3.20)
if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE "C:/dev/vcpkg/scripts/buildsystems/vcpkg.cmake" CACHE FILEPATH "Path to vcpkg toolchain")
endif()

if(NOT DEFINED VCPKG_TARGET_TRIPLET)
    set(VCPKG_TARGET_TRIPLET "x64-mingw-dynamic" CACHE STRING "vcpkg target triplet (default for this machine)")
endif()

project(LibrarySystem LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(WIN32 AND MSVC)
    add_compile_options(/utf-8)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS UNICODE _UNICODE)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# Исходники
add_executable(LibrarySystem
        main.cpp
        Functions.cpp
        Header.h
        Manage.h
)

find_package(libpqxx CONFIG)

if(libpqxx_FOUND)
    message(STATUS "libpqxx found: using libpqxx::pqxx")
    target_link_libraries(LibrarySystem PRIVATE libpqxx::pqxx)
else()
    message(WARNING "libpqxx NOT found by find_package. Ensure vcpkg toolchain is applied at configure time and libpqxx is installed for the target triplet.")
endif()

set(_vcpkg_lib_dir "C:/dev/vcpkg/installed/${VCPKG_TARGET_TRIPLET}/lib")

if(DEFINED PQ_LIB_PATH)
    message(STATUS "Using user-provided PQ_LIB_PATH = ${PQ_LIB_PATH}")
    target_link_libraries(LibrarySystem PRIVATE "${PQ_LIB_PATH}")
else()
    find_library(_pq_lib
            NAMES pq libpq libpq.dll pq.dll
            HINTS "${_vcpkg_lib_dir}"
            "${CMAKE_CURRENT_LIST_DIR}/../vcpkg/installed/${VCPKG_TARGET_TRIPLET}/lib"
            "C:/dev/vcpkg/installed/${VCPKG_TARGET_TRIPLET}/lib"
            PATH_SUFFIXES ""
    )
    if(_pq_lib)
        message(STATUS "Found libpq import library: ${_pq_lib}")
        target_link_libraries(LibrarySystem PRIVATE "${_pq_lib}")
    else()
        message(WARNING "libpq import library NOT found automatically. If link fails, set -DPQ_LIB_PATH to the path to libpq.dll.a or libpq.lib, or install libpq for ${VCPKG_TARGET_TRIPLET} in vcpkg.")
    endif()
endif()
target_compile_definitions(LibrarySystem PRIVATE _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING)
