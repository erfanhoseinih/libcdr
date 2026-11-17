cmake_minimum_required(VERSION 3.15)

project(libcdr LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# ============================================================
# Options
# ============================================================

option(CDR_EMBED_ICC_SWOP
    "Embed the ICC profiles (US Web Coated SWOP, Dot Gain 20%, sRGB) into the library" ON)

set(CDR_ENABLE_PALETTES OFF)

if(CDR_ENABLE_PALETTES)
    set(CDR_PALETTE_SOURCE src/color/palette.c)
     set(CDR_PALETTE_DATA_SOURCE src/color/palette_library.c)
    if(NOT EXISTS "${PROJECT_SOURCE_DIR}/${CDR_PALETTE_DATA_SOURCE}")
        message(FATAL_ERROR
            "CDR_ENABLE_PALETTES=ON but ${CDR_PALETTE_DATA_SOURCE} does not exist. "
            "Generate it with tools/palette_gen.py or configure with -DCDR_ENABLE_PALETTES=OFF")
    endif()
endif()

# ============================================================
# Embedded ICC Profiles (only when CDR_EMBED_ICC_SWOP is ON)
# ============================================================

set(ICC_GENERATED_C "")   # stays empty when the option is OFF

if(CDR_EMBED_ICC_SWOP)
    set(ICC_RESOURCE_DIR "${PROJECT_SOURCE_DIR}/color-resources/icc")
    set(ICC_GENERATED_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
    set(ICC_GENERATED_C "${ICC_GENERATED_DIR}/profiles.c")
    set(ICC_GENERATED_H "${ICC_GENERATED_DIR}/profiles.h")

    set(ICC_PROFILE_FILES
        "${ICC_RESOURCE_DIR}/USWebCoatedSWOP.icc"
        "${ICC_RESOURCE_DIR}/Dot_Gain_20.icc"
        "${ICC_RESOURCE_DIR}/sRGB_IEC61966-2-1_no_black_scaling.icc"
    )

    # fail while configuring, not in the middle of the build
    foreach(icc_file ${ICC_PROFILE_FILES})
        if(NOT EXISTS "${icc_file}")
            message(FATAL_ERROR
                "CDR_EMBED_ICC_SWOP=ON but ${icc_file} is missing "
                "(configure with -DCDR_EMBED_ICC_SWOP=OFF to build without embedded profiles)")
        endif()
    endforeach()

    # Build the ICC generator using the native compiler.
    add_executable(embed_icc_tool
        tools/embed_icc.c
    )

    if(EMSCRIPTEN)
        target_link_options(embed_icc_tool PRIVATE -sNODERAWFS=1 -sENVIRONMENT=node)
    endif()

    # Generate C source and header from ICC files.
    add_custom_command(
        OUTPUT
            "${ICC_GENERATED_C}"
            "${ICC_GENERATED_H}"

        COMMAND
            "${CMAKE_COMMAND}" -E make_directory
            "${ICC_GENERATED_DIR}"

        COMMAND
            embed_icc_tool
            "${ICC_RESOURCE_DIR}"
            "${ICC_GENERATED_C}"
            "${ICC_GENERATED_H}"

        DEPENDS
            embed_icc_tool
            "${PROJECT_SOURCE_DIR}/tools/embed_icc.c"
            ${ICC_PROFILE_FILES}

        COMMENT "Embedding ICC color profiles"

        VERBATIM
    )

    set_source_files_properties(
        "${ICC_GENERATED_C}"
        PROPERTIES GENERATED TRUE
    )
endif()


set(LIBCDR_SOURCES

    src/api/document.c
    src/api/layer.c
    src/api/load.c
    src/api/object.c
    src/api/page.c
    src/api/save.c
    src/api/color.c
    src/api/fill.c
    src/api/transform.c
    src/api/outline.c
    src/api/shape.c


    src/builder/builder_bitmap.c
    src/builder/builder_common.c
    src/builder/builder_common_shape.c
    src/builder/builder_curve.c
    src/builder/builder_ellipse.c
    src/builder/builder_polygon.c
    src/builder/builder_rect.c
    src/builder/builder_style.c
    src/builder/builder_text.c
    src/builder/builder_color.c
    src/builder/builder.c

    src/codec/deflate/deflate.c
    src/codec/json/json.c
    src/codec/json/json_utils.c
    src/codec/riff/riff_reader.c
    src/codec/riff/riff_utils.c
    src/codec/riff/riff_writer.c
    src/codec/xml/xml.c
    src/codec/zip/zip.c


    src/color/icc.c
    ${CDR_PALETTE_SOURCE}
    ${CDR_PALETTE_DATA_SOURCE}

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
    src/export/pdf/pdf_image.c
    src/export/pdf/pdf_shapes.c
    src/export/pdf/pdf_text.c
    src/export/pdf/pdf_writer.c
    src/export/pdf/pdf.c

    src/font/font_axes.c
    src/font/font_face.c
    src/font/font_glyph.c
    src/font/font_locate.c
    src/font/font_outline.c
    src/font/font.c

    src/image/png_write.c

    src/io/io.c

    src/math/measure.c


    src/parser/bitmaps/bitmaps.c
    src/parser/content/chunks/chunk_bmp.c
    src/parser/content/chunks/chunk_doc.c
    src/parser/content/chunks/chunk_fill.c
    src/parser/content/chunks/chunk_icc.c
    src/parser/content/chunks/chunk_loda.c
    src/parser/content/chunks/chunk_object.c
    src/parser/content/chunks/chunk_outline.c
    src/parser/content/chunks/chunk_text.c
    src/parser/content/chunks/chunk_transform.c
    src/parser/content/content_list.c
    src/parser/content/content.c
    src/parser/color/parser_color.c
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
 
 
# ============================================================
# Dependencies
# ============================================================

# Static-only for the bundled libs. Must come before add_subdirectory().
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

# lcms2: only the static library, no tools/tests
set(LCMS2_BUILD_SHARED OFF CACHE BOOL "" FORCE)
set(LCMS2_BUILD_STATIC ON  CACHE BOOL "" FORCE)
set(LCMS2_BUILD_TOOLS  OFF CACHE BOOL "" FORCE)
set(LCMS2_BUILD_TESTS  OFF CACHE BOOL "" FORCE)

add_subdirectory(libs/miniz)
add_subdirectory(libs/lcms2 EXCLUDE_FROM_ALL)

 

if(EMSCRIPTEN)
    # freetype/libpng/zlib come from Emscripten ports
    set(CDR_PORT_FLAGS -sUSE_FREETYPE=1 -sUSE_LIBPNG=1 -sUSE_ZLIB=1)
    add_compile_options(${CDR_PORT_FLAGS})
    add_link_options(${CDR_PORT_FLAGS})

    set(CDR_NATIVE_LIBS "")
else()
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(FREETYPE   REQUIRED IMPORTED_TARGET freetype2)
    pkg_check_modules(FONTCONFIG REQUIRED IMPORTED_TARGET fontconfig)
    pkg_check_modules(PNG        REQUIRED IMPORTED_TARGET libpng)

    set(CDR_NATIVE_LIBS
        PkgConfig::FREETYPE PkgConfig::FONTCONFIG PkgConfig::PNG)
endif()

# ============================================================
# Library
# ============================================================

# NOTE: no quotes around ${ICC_GENERATED_C}: when the option is OFF it is empty,
# and an empty quoted string would be an empty source file name (CMake error).
add_library(cdr STATIC
    ${LIBCDR_SOURCES}
    ${ICC_GENERATED_C}
)

if(CDR_EMBED_ICC_SWOP)
    add_dependencies(cdr embed_icc_tool)
    target_include_directories(cdr PRIVATE "${ICC_GENERATED_DIR}")
    target_compile_definitions(cdr PRIVATE CDR_HAS_EMBEDDED_ICC=1)
else()
    target_compile_definitions(cdr PRIVATE CDR_HAS_EMBEDDED_ICC=0)
endif()

if(CDR_ENABLE_PALETTES)
    target_compile_definitions(cdr PRIVATE CDR_HAS_PALETTES=1)
else()
    target_compile_definitions(cdr PRIVATE CDR_HAS_PALETTES=0)
endif()

if(EMSCRIPTEN)
    target_compile_definitions(cdr PRIVATE CDR_NO_FONTCONFIG=1)
endif()

target_compile_definitions(cdr PRIVATE _XOPEN_SOURCE=700)

target_include_directories(cdr
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
        ${PROJECT_SOURCE_DIR}/include/cdr
        ${PROJECT_SOURCE_DIR}/src
        ${PROJECT_SOURCE_DIR}/src/builder
        ${PROJECT_SOURCE_DIR}/src/codec
        ${PROJECT_SOURCE_DIR}/src/codec/zip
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
    PRIVATE
        # fallback in case the lcms2 target doesn't export its include dir
        ${PROJECT_SOURCE_DIR}/libs/lcms2/include
)

target_link_libraries(cdr PRIVATE
    miniz
    lcms2
    m
    ${CDR_NATIVE_LIBS}
)

if(NOT EMSCRIPTEN)
    add_subdirectory(tools)
endif()

# ============================================================
# Tests / install
# ============================================================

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