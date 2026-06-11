 
set(CDR_TOOLS 
    cdr2svg 
    cdrunzip 
    # folder2cdr 
    cdrconcat
)

foreach(tool ${CDR_TOOLS})
 
    add_executable(${tool} ${tool}.c)
    
 
    target_link_libraries(${tool} PRIVATE cdr)
    
 
    target_include_directories(${tool} PRIVATE 
        ${PROJECT_SOURCE_DIR}/include
        ${PROJECT_SOURCE_DIR}/src
    )
endforeach()
