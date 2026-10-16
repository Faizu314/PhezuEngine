project(EditorCore)

if (PZ_PLATFORM_WINDOWS)
    set(MONO_EXE "${MONO_DIR}/bin/mono.exe")
    set(CS_COMPILER "${MONO_DIR}/lib/mono/4.5/csc.exe")
    set(CS_BUILD_COMMAND ${MONO_EXE} ${CS_COMPILER})
endif()

file(GLOB_RECURSE EDITOR_CORE_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/Source/*.cpp")
file(GLOB_RECURSE EDITOR_CORE_HEADERS "${CMAKE_CURRENT_SOURCE_DIR}/Include/*.hpp")

add_library(EditorCore STATIC ${EDITOR_CORE_SOURCES} ${EDITOR_CORE_HEADERS})
set_target_properties(EditorCore PROPERTIES OUTPUT_NAME EditorCore PREFIX "")

target_include_directories(EditorCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/Include)
target_include_directories(EditorCore PUBLIC ${CMAKE_BINARY_DIR}/Editor/Generated)
target_link_libraries(EditorCore PUBLIC Phezu)

set(EDITOR_DEFINES_HEADER "${CMAKE_BINARY_DIR}/Editor/Generated/EditorDefines.hpp")

if (PZ_PLATFORM_WINDOWS)
    set(ESCAPED_CSHARP_BUILD_COMMAND "\"\\\"${MONO_EXE}\\\" \\\"${CS_COMPILER}\\\"\"")
    set(ESCAPED_DLL_SRC "\"${SCRIPT_CORE_DLL_SRC_DIR}\"")
endif()

set(ESCAPED_RUNTIME_EXE_DIR "\"$<TARGET_FILE_DIR:Runtime>\"")

add_custom_command(
    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_BINARY_DIR}/Editor/Generated"
    OUTPUT "${EDITOR_DEFINES_HEADER}"
    COMMAND ${CMAKE_COMMAND} -DOUT_FILE=${EDITOR_DEFINES_HEADER}
    -DCSHARP_BUILD_COMMAND=${ESCAPED_CSHARP_BUILD_COMMAND}
    -DSCRIPT_CORE_DLL_SRC_DIR=${ESCAPED_DLL_SRC}
    -DRUNTIME_EXE_DIR=${ESCAPED_RUNTIME_EXE_DIR}
    -P "${CMAKE_SOURCE_DIR}/Editor/EditorCore/GenerateEditorDefinesHeader.cmake"
    VERBATIM
)

add_custom_target(EditorDefinesHeader
    DEPENDS "${EDITOR_DEFINES_HEADER}"
)

add_dependencies(EditorCore EditorDefinesHeader)
add_dependencies(EditorCore Runtime)
add_dependencies(EditorCore Phezu)
if (PZ_PLATFORM_WINDOWS)
    add_dependencies(EditorCore ScriptCore)
endif()