cmake_minimum_required(VERSION 3.15)
project(libcdr C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

include_directories(${PROJECT_SOURCE_DIR}/include)

find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBXML2 REQUIRED libxml-2.0)
pkg_check_modules(LIBZIP REQUIRED libzip)

include_directories(${LIBXML2_INCLUDE_DIRS})
link_directories(${LIBXML2_LIBRARY_DIRS})
add_definitions(${LIBXML2_CFLAGS_OTHER})

include_directories(${LIBZIP_INCLUDE_DIRS})
link_directories(${LIBZIP_LIBRARY_DIRS})
add_definitions(${LIBZIP_CFLAGS_OTHER})


set(LIBCDR_SOURCES
    src/cdr.c
    src/decode.c
    src/io.c
    src/parse.c
    src/utils.c
)
 
add_library(cdr STATIC ${LIBCDR_SOURCES})

target_link_libraries(cdr PRIVATE ${LIBXML2_LIBRARIES} ${LIBZIP_LIBRARIES})

 
add_executable(cdr_test main.c)

install(TARGETS cdr DESTINATION lib)
install(DIRECTORY include/ DESTINATION include FILES_MATCHING PATTERN "*.h")

target_link_libraries(cdr_test PRIVATE cdr ${LIBXML2_LIBRARIES} ${LIBZIP_LIBRARIES})

target_compile_definitions(cdr PRIVATE _XOPEN_SOURCE=700)