idf_component_register(SRCS "server.c" "site.c" INCLUDE_DIRS "include" PRIV_REQUIRES esp_http_server)
if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    set(web "${PROJECT_DIR}/www")
    file(GLOB_RECURSE assets CONFIGURE_DEPENDS "${web}/*")
    # Rebuild after removals, even if every remaining file is older.
    set(manifest "${CMAKE_CURRENT_BINARY_DIR}/web-files.txt")
    file(GENERATE OUTPUT "${manifest}" CONTENT "${assets}")
    set(data "${CMAKE_CURRENT_BINARY_DIR}/assets.inc")
    add_custom_command(OUTPUT "${data}"
        COMMAND "${PYTHON}" "${CMAKE_CURRENT_LIST_DIR}/embed.py" "${web}" "${data}"
        DEPENDS "${manifest}" ${assets} "${CMAKE_CURRENT_LIST_DIR}/embed.py" "${CMAKE_CURRENT_LIST_DIR}/CMakeLists.txt"
        VERBATIM)
    target_sources(${COMPONENT_LIB} PRIVATE "${data}")
    target_include_directories(${COMPONENT_LIB} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
endif()
