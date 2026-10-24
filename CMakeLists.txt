cmake_minimum_required(VERSION 3.15)

project(libcdr LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
 

set(LIBCDR_SOURCES

    src/api/document.c
    src/api/layer.c
    src/api/load.c
    src/api/object.c
    src/api/page.c
    src/api/save.c
    src/api/style.c

    
    src/builder/builder_bitmap.c
    src/builder/builder_common.c
    src/builder/builder_curve.c
    src/builder/builder_ellipse.c
    src/builder/builder_polygon.c
    src/builder/builder_rect.c
    src/builder/builder_style.c
    src/builder/builder_text.c
    src/builder/builder.c

    src/codec/deflate/deflate.c
    src/codec/json/json.c
    src/codec/json/json_utils.c
    src/codec/riff/riff_reader.c
    src/codec/riff/riff_utils.c
    src/codec/riff/riff_writer.c
    src/codec/xml/xml.c
    src/codec/zip/zip.c
 
    src/color/color.c
    src/color/icc.c
    src/color/palette.c
    src/color/palette_library.c

    src/context/context.c
    src/context/detect.c

    src/debug/debug.c

    
    src/export/svg/svg_common.c
    src/export/svg/svg_ellipse.c
    src/export/svg/svg_image.c
    src/export/svg/svg_path.c
    src/export/svg/svg_polygon.c
    src/export/svg/svg_rect.c
    src/export/svg/svg_text.c
    src/export/svg/svg.c
 

    src/export/pdf/pdf_content.c
    src/export/pdf/pdf_export.c
    src/export/pdf/pdf_image.c
    src/export/pdf/pdf_shapes.c
    src/export/pdf/pdf_text.c
    src/export/pdf/pdf_writer.c

    src/font/font_axes.c
    src/font/font_face.c
    src/font/font_glyph.c
    src/font/font_locate.c
    src/font/font_outline.c
    src/font/font.c

    src/image/png_write.c

    src/io/io.c

    src/math/measure.c
    src/math/transform.c

 
    src/parser/bitmaps/bitmaps.c
    src/parser/content/content_chunk.c
    src/parser/content/content_list.c
    src/parser/content/content.c
    src/parser/color/color.c
    src/parser/embed/embed.c
    src/parser/font_table/font_table.c
    src/parser/metadata/metadata.c
    src/parser/wl/wl.c
    src/parser/parser.c
  


    src/utils/tokens.c
    src/utils/ustring.c
    src/utils/utils.c

    src/writer/writer.c
  
)

find_package(PkgConfig REQUIRED)
pkg_check_modules(FREETYPE REQUIRED freetype2)
pkg_check_modules(FONTCONFIG REQUIRED fontconfig)
pkg_check_modules(LCMS2 REQUIRED lcms2)
pkg_check_modules(PNG REQUIRED libpng)
 

add_library(cdr STATIC ${LIBCDR_SOURCES})

target_include_directories(cdr
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
        ${PROJECT_SOURCE_DIR}/include/cdr
        ${PROJECT_SOURCE_DIR}/src
        ${PROJECT_SOURCE_DIR}/src/builder
        ${PROJECT_SOURCE_DIR}/src/codec
        ${PROJECT_SOURCE_DIR}/src/color
        ${PROJECT_SOURCE_DIR}/src/context
        ${PROJECT_SOURCE_DIR}/src/debug
        ${PROJECT_SOURCE_DIR}/src/font
        ${PROJECT_SOURCE_DIR}/src/image
        ${PROJECT_SOURCE_DIR}/src/io
        ${PROJECT_SOURCE_DIR}/src/math
        ${PROJECT_SOURCE_DIR}/src/parser
        ${PROJECT_SOURCE_DIR}/src/utils
        ${PROJECT_SOURCE_DIR}/src/writer
        ${PROJECT_SOURCE_DIR}/miniz
        ${PROJECT_SOURCE_DIR}/miniz/build
    PRIVATE
        ${FREETYPE_INCLUDE_DIRS}
        ${FONTCONFIG_INCLUDE_DIRS}
        ${LCMS2_INCLUDE_DIRS}
        ${PNG_INCLUDE_DIRS}
)


target_compile_definitions(cdr PRIVATE _XOPEN_SOURCE=700)

add_subdirectory(tools)

add_subdirectory(miniz)

target_link_libraries(cdr PRIVATE
    miniz
    m
    ${LCMS2_LIBRARIES}
)
  

option(BUILD_TESTS "Build cdr_test executable" OFF)

if(BUILD_TESTS)
    add_executable(cdr_test
        tests/tests.c
        tests/core/test_zip.c
        tests/core/test_detect.c
        tests/parser/test_parse_file.c
    )

    target_link_libraries(cdr_test PRIVATE cdr)
endif()


install(TARGETS cdr DESTINATION lib)

install(
    DIRECTORY include/
    DESTINATION include
    FILES_MATCHING PATTERN "*.h"
)
