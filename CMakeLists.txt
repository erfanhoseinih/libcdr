cmake_minimum_required(VERSION 3.15)
project(libepub C)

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


set(LIBEPUB_SOURCES
    src/libepub.c
)


add_library(epub STATIC ${LIBEPUB_SOURCES})

target_link_libraries(epub PRIVATE ${LIBXML2_LIBRARIES} ${LIBZIP_LIBRARIES})

 
add_executable(epub_test main.c)

install(TARGETS epub DESTINATION lib)
install(DIRECTORY include/ DESTINATION include FILES_MATCHING PATTERN "*.h")

target_link_libraries(epub_test PRIVATE libepub ${LIBXML2_LIBRARIES} ${LIBZIP_LIBRARIES})
