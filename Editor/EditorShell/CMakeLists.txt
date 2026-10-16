project(EditorShell)

file(GLOB_RECURSE EDITOR_SHELL_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/Source/*.cpp")
file(GLOB_RECURSE EDITOR_SHELL_HEADERS "${CMAKE_CURRENT_SOURCE_DIR}/Include/*.hpp")

add_executable(EditorShell ${EDITOR_SHELL_SOURCES} ${EDITOR_SHELL_HEADERS})

target_include_directories(EditorShell PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/Include)
target_link_libraries(EditorShell PRIVATE EditorCore)

add_dependencies(EditorShell EditorCore)