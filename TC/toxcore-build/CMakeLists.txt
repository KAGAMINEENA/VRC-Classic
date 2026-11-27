cmake_minimum_required(VERSION 3.21)
project(VRCClassicToxCore LANGUAGES C CXX)
include(FetchContent)

set(UNITTEST OFF CACHE BOOL "" FORCE)
set(AUTOTEST OFF CACHE BOOL "" FORCE)
set(BUILD_TOXAV OFF CACHE BOOL "" FORCE)
set(MUST_BUILD_TOXAV OFF CACHE BOOL "" FORCE)
set(DHT_BOOTSTRAP OFF CACHE BOOL "" FORCE)
set(BOOTSTRAP_DAEMON OFF CACHE BOOL "" FORCE)
set(BUILD_FUN_UTILS OFF CACHE BOOL "" FORCE)
set(BUILD_MISC_TESTS OFF CACHE BOOL "" FORCE)
set(BUILD_FUZZ_TESTS OFF CACHE BOOL "" FORCE)
set(ENABLE_SHARED OFF CACHE BOOL "" FORCE)
set(ENABLE_STATIC ON CACHE BOOL "" FORCE)
if(MSVC)
  set(MSVC_STATIC_SODIUM ON CACHE BOOL "" FORCE)
endif()

# vcpkg installs pkgconf as a host tool, but CMake's FindPkgConfig does not
# reliably discover it from the manifest installation on every Windows setup.
# Point FindPkgConfig at the exact host executable and expose target .pc files.
if(WIN32 AND VCPKG_INSTALLED_DIR)
  if(NOT VCPKG_HOST_TRIPLET)
    set(VCPKG_HOST_TRIPLET "x64-windows")
  endif()
  if(NOT VCPKG_TARGET_TRIPLET)
    set(VCPKG_TARGET_TRIPLET "x64-windows-static-md")
  endif()

  set(_vrc_pkgconf "${VCPKG_INSTALLED_DIR}/${VCPKG_HOST_TRIPLET}/tools/pkgconf/pkgconf.exe")
  if(EXISTS "${_vrc_pkgconf}")
    set(PKG_CONFIG_EXECUTABLE "${_vrc_pkgconf}" CACHE FILEPATH "vcpkg host pkgconf executable" FORCE)
    get_filename_component(_vrc_pkgconf_dir "${_vrc_pkgconf}" DIRECTORY)
    list(PREPEND CMAKE_PROGRAM_PATH "${_vrc_pkgconf_dir}")
  else()
    message(FATAL_ERROR
      "vcpkg installed pkgconf dependency, but its executable was not found: ${_vrc_pkgconf}. "
      "Check VCPKG_INSTALLED_DIR and the x64-windows host triplet.")
  endif()

  set(_vrc_pkgconfig_dirs
    "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/lib/pkgconfig"
    "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/share/pkgconfig"
    "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/debug/lib/pkgconfig"
    "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/debug/share/pkgconfig")
  list(JOIN _vrc_pkgconfig_dirs ";" _vrc_pkgconfig_path)
  if(DEFINED ENV{PKG_CONFIG_PATH} AND NOT "$ENV{PKG_CONFIG_PATH}" STREQUAL "")
    string(APPEND _vrc_pkgconfig_path ";$ENV{PKG_CONFIG_PATH}")
  endif()
  set(ENV{PKG_CONFIG_PATH} "${_vrc_pkgconfig_path}")
  message(STATUS "Using vcpkg pkgconf: ${_vrc_pkgconf}")
  message(STATUS "Using vcpkg pkg-config paths for ${VCPKG_TARGET_TRIPLET}")
endif()

# c-toxcore v0.2.25 includes <pthread.h> even on MSVC.  The vcpkg
# pthreads port supplies PThreads4W; load its imported target before the
# upstream CMake project performs its dependency checks.
if(WIN32)
  find_package(PThreads4W CONFIG REQUIRED)
  if(NOT TARGET PThreads4W::PThreads4W)
    message(FATAL_ERROR "PThreads4W was found but did not define PThreads4W::PThreads4W.")
  endif()
  message(STATUS "Using PThreads4W headers and library from vcpkg.")
endif()

# Keep the TC API pinned even when this build directory contains an older cache.
set(VRC_TOXCORE_TAG "v0.2.25" CACHE STRING "TokTok/c-toxcore release tag" FORCE)
FetchContent_Declare(vrc_toxcore_025
  GIT_REPOSITORY https://github.com/TokTok/c-toxcore.git
  GIT_TAG ${VRC_TOXCORE_TAG}
  GIT_SHALLOW TRUE
  GIT_SUBMODULES_RECURSE TRUE)
FetchContent_MakeAvailable(vrc_toxcore_025)

# Verify that the downloaded header actually exposes the API version expected
# by TC. A separate FetchContent key avoids reusing older cached checkouts.
set(_vrc_tox_header "${vrc_toxcore_025_SOURCE_DIR}/toxcore/tox.h")
if(NOT EXISTS "${_vrc_tox_header}")
  message(FATAL_ERROR "Fetched c-toxcore header was not found: ${_vrc_tox_header}")
endif()
file(READ "${_vrc_tox_header}" _vrc_tox_header_text)
foreach(_part MAJOR MINOR PATCH)
  string(REGEX MATCH "#[ \t]*define[ \t]+TOX_VERSION_${_part}[ \t]+([0-9]+)" _vrc_match "${_vrc_tox_header_text}")
  if(NOT _vrc_match)
    message(FATAL_ERROR "Could not read TOX_VERSION_${_part} from ${_vrc_tox_header}")
  endif()
  set(_vrc_tox_${_part} "${CMAKE_MATCH_1}")
endforeach()
message(STATUS "Fetched c-toxcore API header version: ${_vrc_tox_MAJOR}.${_vrc_tox_MINOR}.${_vrc_tox_PATCH}")
if(NOT _vrc_tox_MAJOR EQUAL 0 OR NOT _vrc_tox_MINOR EQUAL 2 OR _vrc_tox_PATCH LESS 25)
  message(FATAL_ERROR "c-toxcore API ${_vrc_tox_MAJOR}.${_vrc_tox_MINOR}.${_vrc_tox_PATCH} is older than the TC-required API 0.2.25.")
endif()
if(NOT TARGET toxcore_static)
  message(FATAL_ERROR "c-toxcore did not create toxcore_static.")
endif()
if(WIN32)
  target_link_libraries(toxcore_static PRIVATE PThreads4W::PThreads4W)
endif()
set_target_properties(toxcore_static PROPERTIES
  ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/toxcore-lib/$<CONFIG>")
