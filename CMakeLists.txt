cmake_minimum_required(VERSION 3.15)

project(libcdr LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
 

set(LIBCDR_SOURCES

    src/api/convert.c
    src/api/document.c
    src/api/load.c
    src/api/save.c


    src/core/codec.c
    src/core/context.c
    src/core/read.c
    src/core/detect.c
    src/core/font.c
    src/core/tokens.c
    src/core/utils.c
    src/core/io.c
    src/core/ustring.c
    src/core/color.c
    src/core/measure.c
    src/core/debug.c
    src/core/transform.c
        src/core/icc.c


    src/riff/riff_reader.c
    src/riff/riff_utils.c
    src/riff/riff_writer.c

    src/xml/xml.c

    src/json/json.c
    src/json/json_utils.c

    
    src/deflate/deflate.c
    
    src/zip/zip.c

    src/parse/layout_loader.c
    src/parse/parse_chunks.c
    src/parse/parse_metadata.c
    src/parse/parse.c

    src/export/svg.c
    src/export/pdf.c

)
find_package(PkgConfig REQUIRED)
pkg_check_modules(FREETYPE REQUIRED freetype2)
pkg_check_modules(FONTCONFIG REQUIRED fontconfig)
pkg_check_modules(LCMS2 REQUIRED lcms2)

add_library(cdr STATIC ${LIBCDR_SOURCES})

target_include_directories(cdr
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
        ${PROJECT_SOURCE_DIR}/src/core
        ${PROJECT_SOURCE_DIR}/miniz
        ${PROJECT_SOURCE_DIR}/miniz/build
        ${PROJECT_SOURCE_DIR}/src
        ${PROJECT_SOURCE_DIR}/src/parse
        ${PROJECT_SOURCE_DIR}/src/riff
        ${PROJECT_SOURCE_DIR}/src/xml
        ${PROJECT_SOURCE_DIR}/src/json
        ${PROJECT_SOURCE_DIR}/src/zip
        ${PROJECT_SOURCE_DIR}/src/deflate
    PRIVATE
        ${FREETYPE_INCLUDE_DIRS}
        ${FONTCONFIG_INCLUDE_DIRS}
        ${LCMS2_INCLUDE_DIRS}
)


target_compile_definitions(cdr PRIVATE _XOPEN_SOURCE=700)

add_subdirectory(tools)

add_subdirectory(miniz)

target_link_libraries(cdr PRIVATE
    miniz
    m
    ${LCMS2_LIBRARIES}
)
  

add_executable(cdr_test
    tests/tests.c
    tests/core/test_zip.c
    tests/core/test_detect.c
    tests/parser/test_parse_file.c
)

 
target_link_libraries(cdr_test PRIVATE cdr)

install(TARGETS cdr DESTINATION lib)

install(
    DIRECTORY include/
    DESTINATION include
    FILES_MATCHING PATTERN "*.h"
)
