project(EditorGUI)

file(GLOB_RECURSE EDITOR_GUI_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/Source/*.cpp")
file(GLOB_RECURSE EDITOR_GUI_HEADERS "${CMAKE_CURRENT_SOURCE_DIR}/Include/*.hpp")

if (PZ_PLATFORM_WINDOWS)
	add_executable(EditorGUI WIN32 ${EDITOR_GUI_SOURCES} ${EDITOR_GUI_HEADERS})
endif()

target_include_directories(EditorGUI PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/Include)
target_link_libraries(EditorGUI PRIVATE EditorCore)

add_dependencies(EditorGUI EditorCore)