set(EXAMPLE_NAME cpp-webview2-example)

# 前端 dist 目录
set(DIST_DIR "${CMAKE_SOURCE_DIR}/frontend/dist")
file(GLOB_RECURSE DIST_FILES RELATIVE "${DIST_DIR}" "${DIST_DIR}/*")
set(DIST_DEPENDS "")
foreach (REL_PATH ${DIST_FILES})
    list(APPEND DIST_DEPENDS "${DIST_DIR}/${REL_PATH}")
endforeach ()

add_custom_command(
        OUTPUT
        ${CMAKE_CURRENT_BINARY_DIR}/WindowsProject.rc
        ${CMAKE_CURRENT_BINARY_DIR}/dist_map.txt
        ${CMAKE_CURRENT_BINARY_DIR}/dist_version.txt
        COMMAND ${CMAKE_COMMAND}
        -D GENERATED_RC=${CMAKE_CURRENT_BINARY_DIR}/WindowsProject.rc
        -D MANIFEST_PATH=${CMAKE_CURRENT_SOURCE_DIR}/resource/application.manifest
        -D APP_ICON_PATH=${CMAKE_CURRENT_SOURCE_DIR}/resource/icon.ico
        -D BRIDGE_SCRIPT_PATH=${CMAKE_CURRENT_SOURCE_DIR}/resource/bridge.js
        -D DIST_DIR=${DIST_DIR}
        -D DIST_MAP=${CMAKE_CURRENT_BINARY_DIR}/dist_map.txt
        -D DIST_VERSION=${CMAKE_CURRENT_BINARY_DIR}/dist_version.txt
        -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/GenerateRC.cmake
        DEPENDS
        ${CMAKE_CURRENT_SOURCE_DIR}/resource/application.manifest
        ${CMAKE_CURRENT_SOURCE_DIR}/resource/icon.ico
        ${CMAKE_CURRENT_SOURCE_DIR}/resource/bridge.js
        ${DIST_DEPENDS}
)

add_executable(${EXAMPLE_NAME} main.cpp ${CMAKE_CURRENT_BINARY_DIR}/WindowsProject.rc)
target_include_directories(${EXAMPLE_NAME} PUBLIC ${PROJECT_SOURCE_DIR}/third-party/include)
target_link_libraries(${EXAMPLE_NAME} PRIVATE platform-win32 webview2-win32)
target_link_libraries(${EXAMPLE_NAME} PRIVATE Shlwapi)
target_compile_definitions(${EXAMPLE_NAME} PRIVATE UNICODE _UNICODE)
target_compile_definitions(${EXAMPLE_NAME} PRIVATE
        $<$<CONFIG:Debug>:DEBUG_BUILD>
)

target_link_options(${EXAMPLE_NAME} PRIVATE
        $<$<CONFIG:Debug>:/SUBSYSTEM:CONSOLE>
        $<$<NOT:$<CONFIG:Debug>>:/SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup>
)

set_target_properties(
        ${EXAMPLE_NAME}
        PROPERTIES
        LINK_FLAGS "/MANIFEST:NO"
)

message("CMAKE_SOURCE_DIR: ${CMAKE_SOURCE_DIR}")
message("CMAKE_CURRENT_SOURCE_DIR: ${CMAKE_CURRENT_SOURCE_DIR}")
