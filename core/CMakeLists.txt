cmake_minimum_required(VERSION 3.13)
project(tvcore VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)

if(POLICY CMP0169)
    cmake_policy(SET CMP0169 OLD)
endif()

include(FetchContent)

macro(tvcore_make_available dep)
    string(TOLOWER "${dep}" dep_lower)
    FetchContent_GetProperties(${dep})
    if(NOT ${dep_lower}_POPULATED)
        FetchContent_Populate(${dep})
        add_subdirectory("${${dep_lower}_SOURCE_DIR}" "${${dep_lower}_BINARY_DIR}")
    endif()
endmacro()

# 1. Mbed TLS 3.6.8 LTS
set(ENABLE_TESTING OFF CACHE BOOL "" FORCE)
set(ENABLE_PROGRAMS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    mbedtls
    GIT_REPOSITORY https://github.com/Mbed-TLS/mbedtls.git
    GIT_TAG        v3.6.8
    GIT_SHALLOW    TRUE
)
tvcore_make_available(mbedtls)

# 2. nlohmann/json
FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG        v3.11.3
    GIT_SHALLOW    TRUE
)
tvcore_make_available(nlohmann_json)

# 3. QuickJS-ng (v0.12.1+ fixes GCC 15 -Werror build issues)
set(QJS_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(QJS_BUILD_CLI OFF CACHE BOOL "" FORCE)
set(QJS_ENABLE_ASAN OFF CACHE BOOL "" FORCE)
set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    quickjs_ng
    GIT_REPOSITORY https://github.com/quickjs-ng/quickjs.git
    GIT_TAG        v0.12.1
    GIT_SHALLOW    TRUE
)
set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -lm")
set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -lm")
tvcore_make_available(quickjs_ng)

set(TVCORE_LIB_SOURCES
    src/net/http_client.cpp
    src/net/remote_config.cpp
    src/yt/innertube_client.cpp
    src/yt/oauth_tv.cpp
    src/yt/js_solver.cpp
    src/yt/sponsorblock.cpp
    src/yt/lyrics_client.cpp
    src/yt/parsers/feed_parser.cpp
    src/media/mp4_demuxer.cpp
    src/media/webm_demuxer.cpp
    src/player/packet_buffer.cpp
    src/player/playback_engine.cpp
    src/player/esplayer_sink.cpp
    src/player/stub_sink.cpp
)

add_library(tvcore_static STATIC ${TVCORE_LIB_SOURCES})
target_compile_definitions(mbedcrypto PRIVATE MBEDTLS_NO_PLATFORM_ENTROPY)

target_include_directories(tvcore_static
    PUBLIC  ${CMAKE_CURRENT_SOURCE_DIR}/include
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(tvcore_static PUBLIC
    mbedtls
    mbedx509
    mbedcrypto
    nlohmann_json::nlohmann_json
    qjs
    m
    pthread
    dl
)

add_library(tvcore SHARED src/api/core_api.cpp)
target_include_directories(tvcore
    PUBLIC  ${CMAKE_CURRENT_SOURCE_DIR}/include
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_link_libraries(tvcore PRIVATE tvcore_static)

if(CMAKE_CROSSCOMPILING)
    target_link_options(tvcore PRIVATE -static-libstdc++ -static-libgcc)
else()
    add_executable(cli_runner tools/cli_runner.cpp)
    target_link_libraries(cli_runner PRIVATE tvcore)

    enable_testing()
    FetchContent_Declare(
        Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG        v3.5.4
        GIT_SHALLOW    TRUE
    )
    tvcore_make_available(Catch2)

    add_executable(tvcore_tests ../tests/core/test_core.cpp)
    target_include_directories(tvcore_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_link_libraries(tvcore_tests PRIVATE tvcore_static Catch2::Catch2WithMain)
    add_test(NAME tvcore_unit_tests COMMAND tvcore_tests)
endif()
