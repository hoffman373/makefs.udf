cmake_minimum_required(VERSION 3.13)
project(makefs.udf C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBBSD REQUIRED libbsd)

add_executable(makefs.udf
    src/makefs.c
    src/walk.c
    src/udf.c
    src/misc.c
    src/pack_dev.c
    src/spec.c
    src/udf/udf_core.c
    src/udf/udf_osta.c
    src/compat.c
    src/setmode.c
)

target_include_directories(makefs.udf PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/include/udf
    ${LIBBSD_INCLUDE_DIRS}
)

target_compile_definitions(makefs.udf PRIVATE
    _GNU_SOURCE
    HAVE_NBTOOL_CONFIG_H=1
    MAKEFS
)

target_compile_options(makefs.udf PRIVATE
    -O2
    -g
    -Wall
    -Wno-unused-function
    -Wno-address-of-packed-member
    -Wno-stringop-truncation
    -Wno-format-truncation
)

set_source_files_properties(src/setmode.c PROPERTIES
    COMPILE_OPTIONS "-Wno-use-after-free"
)

target_link_libraries(makefs.udf PRIVATE
    ${LIBBSD_LIBRARIES}
    m
)

install(TARGETS makefs.udf DESTINATION bin)
