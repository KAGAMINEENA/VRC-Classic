cmake_minimum_required(VERSION 3.21)

# Optional integrations are disabled in the default build. vcpkg features are
# enabled only when the corresponding implementation is selected.
option(VRC_ENABLE_TC_T "Build TC-T (Tox transport)" OFF)
option(VRC_ENABLE_TC_E "Include the reserved TC-E implementation page" OFF)
option(VRC_ENABLE_GC_K "Build the GC-K implementation" OFF)
option(VRC_ENABLE_GC_D "Include the reserved GC-D implementation page" OFF)
option(VRC_ENABLE_GC_B "Include the reserved GC-B implementation page" OFF)
option(VRC_ENABLE_GC_K_WEBVIEW2 "Embed the KOOK WebApp using Microsoft WebView2" OFF)

set(_vrc_manifest_features ${VCPKG_MANIFEST_FEATURES})
if(VRC_ENABLE_TC_T)
  list(APPEND _vrc_manifest_features tc-t)
endif()
if(VRC_ENABLE_GC_K AND VRC_ENABLE_GC_K_WEBVIEW2)
  list(APPEND _vrc_manifest_features gc-k-webview2)
elseif(VRC_ENABLE_GC_K_WEBVIEW2)
  message(FATAL_ERROR "VRC_ENABLE_GC_K_WEBVIEW2=ON requires VRC_ENABLE_GC_K=ON.")
endif()
list(REMOVE_DUPLICATES _vrc_manifest_features)
if(_vrc_manifest_features)
  set(VCPKG_MANIFEST_FEATURES "${_vrc_manifest_features}" CACHE STRING
      "vcpkg manifest features required by VRC Classic" FORCE)
endif()

project(VRCClassic LANGUAGES C CXX RC)
if(NOT WIN32)
  message(FATAL_ERROR "VRC Classic is a Windows-only Win32 application.")
endif()

set(VRC_ENABLE_TC_MODULE OFF)
if(VRC_ENABLE_TC_T OR VRC_ENABLE_TC_E)
  set(VRC_ENABLE_TC_MODULE ON)
endif()
set(VRC_ENABLE_GC_MODULE OFF)
if(VRC_ENABLE_GC_K OR VRC_ENABLE_GC_D OR VRC_ENABLE_GC_B)
  set(VRC_ENABLE_GC_MODULE ON)
endif()

set(VRC_CLASSIC_SOURCES
  src/VRCClassic.cpp
  TC/TCModule.h
  TC/TCBioMarker.h
  GC/GCModule.h
  VRCClassicTheme.h
  VRCClassicStorage.h
  VRCClassicFriendNetwork.h
  VRCClassicFriendNetworkFilter.h
  VRCClassicListScroll.h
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
if(VRC_ENABLE_TC_MODULE)
  list(APPEND VRC_CLASSIC_SOURCES TC/TCModule.cpp)
else()
  list(APPEND VRC_CLASSIC_SOURCES TC/TCModuleStub.cpp)
endif()
if(VRC_ENABLE_GC_MODULE)
  list(APPEND VRC_CLASSIC_SOURCES GC/GCModule.cpp)
else()
  list(APPEND VRC_CLASSIC_SOURCES GC/GCModuleStub.cpp)
endif()
if(VRC_ENABLE_GC_K)
  list(APPEND VRC_CLASSIC_SOURCES GC/GCK/GCKModule.cpp GC/GCK/GCKModule.h GC/GCK/GCKBridgeProtocol.h GC/GCK/GCKLayout.h)
endif()

add_executable(VRCClassic WIN32 ${VRC_CLASSIC_SOURCES})
target_compile_features(VRCClassic PRIVATE cxx_std_17)
target_compile_definitions(VRCClassic PRIVATE UNICODE _UNICODE WINVER=0x0601 _WIN32_WINNT=0x0601 _WIN32_IE=0x0600)
if(VRC_ENABLE_TC_MODULE)
  target_compile_definitions(VRCClassic PRIVATE VRC_ENABLE_TC_MODULE=1)
endif()
if(VRC_ENABLE_GC_MODULE)
  target_compile_definitions(VRCClassic PRIVATE VRC_ENABLE_GC_MODULE=1)
endif()
target_link_libraries(VRCClassic PRIVATE comctl32 winhttp uxtheme shell32 advapi32 crypt32 gdiplus ole32 winmm comdlg32 bcrypt)
set(VRC_TOXCORE_TAG "v0.2.25" CACHE STRING "TokTok/c-toxcore release tag" FORCE)

if(VRC_ENABLE_TC_T)
  # Windows では FindPkgConfig が vcpkg のホスト側 pkgconf を自動検出できないことがある。
  # c-toxcore の find_package(PkgConfig) より前に、実行ファイルを明示しておく。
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

  # c-toxcore v0.2.25 は MSVC でも <pthread.h> を読み込む。vcpkg の
  # pthreads ポートが PThreads4W を提供するので、上流の CMake が依存関係を調べる前に
  # インポート済みターゲットを読み込んでおく。
  if(WIN32)
    find_package(PThreads4W CONFIG REQUIRED)
    if(NOT TARGET PThreads4W::PThreads4W)
      message(FATAL_ERROR "PThreads4W was found but did not define PThreads4W::PThreads4W.")
    endif()
    message(STATUS "Using PThreads4W headers and library from vcpkg.")
  endif()

  include(FetchContent)
  # TC の通信エンジンは、この CMake ビルド内で静的ライブラリとして作る。
  # TC の Win32 ページ本体は、常に VRCClassic.exe に組み込む。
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

  # FetchContent が古い、または想定外のソースを取得した場合は、設定時点で
  # ヘッダーのバージョンを確認して止める。上で content key を変えてあるので、
  # 古い _deps/vrc_toxcore-src のチェックアウトをそのまま再利用しない。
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
  target_compile_definitions(VRCClassic PRIVATE VRC_ENABLE_TC_MODULE=1 TC_WITH_TOXCORE=1 TC_TOXCORE_SOURCE_TREE=1 TC_BUILD_T=1)
  target_include_directories(VRCClassic PRIVATE "${vrc_toxcore_025_SOURCE_DIR}")
  target_link_libraries(VRCClassic PRIVATE toxcore_static PThreads4W::PThreads4W iphlpapi ws2_32)
  message(STATUS "Integrated TC enabled: TokTok/c-toxcore ${VRC_TOXCORE_TAG}, statically linked into VRCClassic.exe.")
else()
  message(WARNING "TC-T transport is disabled (VRC_ENABLE_TC_T=OFF).")
endif()

if(VRC_ENABLE_TC_E)
  target_compile_definitions(VRCClassic PRIVATE VRC_ENABLE_TC_MODULE=1)
  target_compile_definitions(VRCClassic PRIVATE TC_BUILD_E=1)
endif()
if(VRC_ENABLE_GC_K)
  target_compile_definitions(VRCClassic PRIVATE GC_BUILD_K=1)
  if(VRC_ENABLE_GC_K_WEBVIEW2)
    find_package(unofficial-webview2 CONFIG REQUIRED)
    target_compile_definitions(VRCClassic PRIVATE GC_GCK_WEBVIEW2=1)
    target_link_libraries(VRCClassic PRIVATE ws2_32 unofficial::webview2::webview2)
    message(STATUS "GC-K: embedded official KOOK WebApp enabled through WebView2.")
  else()
    message(STATUS "GC-K: WebView2 SDK integration is disabled for this build.")
  endif()
endif()
if(VRC_ENABLE_GC_D)
  target_compile_definitions(VRCClassic PRIVATE GC_BUILD_D=1)
endif()
if(VRC_ENABLE_GC_B)
  target_compile_definitions(VRCClassic PRIVATE GC_BUILD_B=1)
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

if(VRC_ENABLE_TC_MODULE)
  add_custom_command(TARGET VRCClassic POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:VRCClassic>/TC/sounds"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
      "${CMAKE_CURRENT_SOURCE_DIR}/TC/sounds"
      "$<TARGET_FILE_DIR:VRCClassic>/TC/sounds")
endif()
