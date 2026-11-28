cmake_minimum_required(VERSION 3.21)
project(VRCClassic LANGUAGES C CXX RC)

if(NOT WIN32)
  message(FATAL_ERROR "VRC Classic is a Windows-only Win32 application.")
endif()

option(VRC_ENABLE_TOXCORE "Build and statically link TokTok/c-toxcore with VRC Classic" ON)
# Pin the API used by TC. FORCE also prevents an older value retained in a
# copied CMakeCache.txt from silently selecting an older API snapshot.
set(VRC_TOXCORE_TAG "v0.2.25" CACHE STRING "TokTok/c-toxcore release tag" FORCE)

add_executable(VRCClassic WIN32
  src/VRCClassic.cpp
  TC/TCModule.cpp
  TC/TCModule.h
  TC/TCBioMarker.h
  VRCClassicTheme.h
  VRCClassicStorage.h
  resource.h
  VRCClassic.rc
  assets/VALENTINE.bin
  assets/VALENTINE_WATERMARK.png
  assets/VALENTINE_BUTTON.png
  assets/VALENTINE_MENU.png
  assets/VALENTINE_HEADER.png
  assets/valentine_app.ico
  assets/VALENTINE_TRANSFER_COMPUTER.png
  assets/VALENTINE_TRANSFER_SERVER.png)
target_compile_features(VRCClassic PRIVATE cxx_std_17)
target_compile_definitions(VRCClassic PRIVATE UNICODE _UNICODE WINVER=0x0601 _WIN32_WINNT=0x0601 _WIN32_IE=0x0600)
target_link_libraries(VRCClassic PRIVATE comctl32 winhttp uxtheme shell32 advapi32 crypt32 gdiplus ole32 winmm comdlg32 bcrypt)

if(VRC_ENABLE_TOXCORE)
  # FindPkgConfig may not discover vcpkg's host pkgconf executable automatically
  # on Windows. Resolve it explicitly before c-toxcore calls find_package(PkgConfig).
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
      message(FATAL_ERROR "vcpkg pkgconf executable not found: ${_vrc_pkgconf}")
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
  endif()

  # c-toxcore v0.2.25 includes <pthread.h> even on MSVC. The vcpkg
  # pthreads port supplies PThreads4W; load its imported target before the
  # upstream CMake project performs its dependency checks.
  if(WIN32)
    find_package(PThreads4W CONFIG REQUIRED)
    if(NOT TARGET PThreads4W::PThreads4W)
      message(FATAL_ERROR "PThreads4W was found but did not define PThreads4W::PThreads4W.")
    endif()
    message(STATUS "Using PThreads4W headers and library from vcpkg.")
  endif()

  include(FetchContent)
  # TC's network engine is a static library built in this same CMake build.
  # The TC Win32 page itself always remains part of VRCClassic.exe.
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
  FetchContent_Declare(vrc_toxcore_025
    GIT_REPOSITORY https://github.com/TokTok/c-toxcore.git
    GIT_TAG ${VRC_TOXCORE_TAG}
    GIT_SHALLOW TRUE
    GIT_SUBMODULES_RECURSE TRUE)
  FetchContent_MakeAvailable(vrc_toxcore_025)

  # Fail at configure time with the exact header version if FetchContent ever
  # resolves a stale or unexpected source tree. The renamed content key above
  # ensures old _deps/vrc_toxcore-src checkouts are not silently reused.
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
    message(FATAL_ERROR "c-toxcore API ${_vrc_tox_MAJOR}.${_vrc_tox_MINOR}.${_vrc_tox_PATCH} is older than the TC-required API 0.2.25. Remove the old ToxCore cache and reconfigure.")
  endif()
  if(NOT TARGET toxcore_static)
    message(FATAL_ERROR "c-toxcore did not create toxcore_static. Check vcpkg/libsodium and the CMake output.")
  endif()
  target_link_libraries(toxcore_static PRIVATE PThreads4W::PThreads4W)
  set_target_properties(toxcore_static PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/toxcore-lib/$<CONFIG>")
  target_compile_definitions(VRCClassic PRIVATE TC_WITH_TOXCORE=1 TC_TOXCORE_SOURCE_TREE=1)
  target_include_directories(VRCClassic PRIVATE "${vrc_toxcore_025_SOURCE_DIR}")
  target_link_libraries(VRCClassic PRIVATE toxcore_static PThreads4W::PThreads4W iphlpapi ws2_32)
  message(STATUS "Integrated TC enabled: TokTok/c-toxcore ${VRC_TOXCORE_TAG}, statically linked into VRCClassic.exe.")
else()
  message(WARNING "TC page is embedded, but Tox networking is disabled (VRC_ENABLE_TOXCORE=OFF).")
endif()

if(MSVC)
  target_compile_options(VRCClassic PRIVATE /W4 /utf-8 /permissive-)
endif()

add_custom_command(TARGET VRCClassic POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_CURRENT_SOURCE_DIR}/assets"
    "$<TARGET_FILE_DIR:VRCClassic>/assets")

add_custom_command(TARGET VRCClassic POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E make_directory
    "$<TARGET_FILE_DIR:VRCClassic>/sounds/builtin"
  COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_CURRENT_SOURCE_DIR}/sounds/builtin"
    "$<TARGET_FILE_DIR:VRCClassic>/sounds/builtin")

add_custom_command(TARGET VRCClassic POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:VRCClassic>/TC/sounds"
  COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_CURRENT_SOURCE_DIR}/TC/sounds"
    "$<TARGET_FILE_DIR:VRCClassic>/TC/sounds")
