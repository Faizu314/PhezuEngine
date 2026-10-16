project(Editor)

add_subdirectory(EditorCore)
add_subdirectory(EditorGUI)

if (PZ_PLATFORM_WINDOWS)
	add_subdirectory(EditorShell)
endif()