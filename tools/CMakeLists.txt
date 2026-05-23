
add_executable(cdr2svg cdr2svg.c)
target_link_libraries(cdr2svg libcdr)

add_executable(cdrunzip cdrunzip.c)
target_link_libraries(cdrunzip libcdr)

add_executable(folder2cdr folder2cdr.c)
target_link_libraries(folder2cdr libcdr)

add_executable(cdrconcat cdrconcat.c)
target_link_libraries(cdrconcat libcdr)

 