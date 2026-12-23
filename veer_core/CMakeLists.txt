cmake_minimum_required(VERSION 3.21..4.4)

set(VEER_CORE_SOURCES
    src/arena_buffer.cpp
    src/file.cpp
    src/log.cpp
    src/math_utils.cpp
    src/timing.cpp
)

set(VEER_CORE_HEADERS
    include/veer_core/arena_buffer.h
    include/veer_core/bits.h
    include/veer_core/chunks.h
    include/veer_core/error_code.h
    include/veer_core/file.h
    include/veer_core/log.h
    include/veer_core/math_utils.h
    include/veer_core/timing.h
    include/veer_core/utils.h
)

add_library(veer_core STATIC
    ${VEER_CORE_SOURCES}
    ${VEER_CORE_HEADERS}
)

target_include_directories(
    veer_core
    PRIVATE
        ../extern/glm
        ../extern/spiel
)

veer_target_common(veer_core)
