cmake_minimum_required(VERSION 3.25)

project(OrionEditor VERSION 0.0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED True)
set(CMAKE_CXX_EXTENSIONS False)

set(OrionEditor_SOURCES
        Sources/EditorApplication.cpp
        Sources/EditorApplication.h
        Sources/Main.cpp
)

add_executable(OrionEditor ${OrionEditor_SOURCES})
set_target_properties(OrionEditor PROPERTIES LINKER_LANGUAGE CXX)
target_include_directories(OrionEditor PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/Sources>
        $<INSTALL_INTERFACE:OrionEditor>
)

# --- [ Defines ] ---
target_compile_definitions(OrionEngine PUBLIC
        ORION_EDITOR_VERSION_MAJOR=${PROJECT_VERSION_MAJOR}
        ORION_EDITOR_VERSION_MINOR=${PROJECT_VERSION_MINOR}
        ORION_EDITOR_VERSION_PATCH=${PROJECT_VERSION_PATCH}
        $<$<CONFIG:Debug,RelWithDebInfo>:ORION_BUILD_DEBUG>
        $<$<CONFIG:Release>:ORION_BUILD_RELEASE>
        $<$<CONFIG:Distribution>:ORION_BUILD_DISTRIBUTION>
)
# --- [ Libraries ] ---
message(STATUS "--- [ Library: OrionEngine ] ---")
target_link_libraries(OrionEditor PUBLIC OrionEngine)

if (ORION_BUILD_TESTS)
    add_subdirectory(Tests)
endif ()

# --- [ Build Info ] ---
string(TOUPPER ${CMAKE_BUILD_TYPE} ORION_EDITOR_BUILD_TYPE)
string(TIMESTAMP ORION_EDITOR_BUILD_TIME "%Y-%m-%d %H:%M:%S" UTC)

message(STATUS "")
message(STATUS "-------------------------------- [ ORION EDITOR ] --------------------------------")
message(STATUS " -> Editor Name           : ${PROJECT_NAME}")
message(STATUS " -> Editor Version        : ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}.${PROJECT_VERSION_PATCH}")
message(STATUS " -> Editor Build Date     : ${ORION_EDITOR_BUILD_TIME}")
message(STATUS "--------------------------------------------------------------------------------")
message(STATUS " -> Build Type            : ${CMAKE_BUILD_TYPE}")
message(STATUS " -> Build Host Platform   : ${CMAKE_HOST_SYSTEM}")
message(STATUS " -> Build Target Platform : ${CMAKE_SYSTEM}")
message(STATUS " -> Build Tests           : ${ORION_ENGINE_BUILD_TESTS}")
message(STATUS "--------------------------------------------------------------------------------")
message(STATUS " -> C Compiler            : ${CMAKE_C_COMPILER} ${CMAKE_C_COMPILER_VERSION}")
message(STATUS " -> CXX Compiler          : ${CMAKE_CXX_COMPILER} ${CMAKE_CXX_COMPILER_VERSION}")
message(STATUS " -> Linker                : ${CMAKE_LINKER}")
message(STATUS "--------------------------------------------------------------------------------")
message(STATUS " -> C Flags               : ${CMAKE_C_FLAGS} ${CMAKE_C_FLAGS_${ORION_ENGINE_BUILD_TYPE}}")
message(STATUS " -> CXX Flags             : ${CMAKE_CXX_FLAGS} ${CMAKE_CXX_FLAGS_${ORION_ENGINE_BUILD_TYPE}}")
message(STATUS " -> Linker Flags          : ${CMAKE_EXE_LINKER_FLAGS} ${CMAKE_EXE_LINKER_FLAGS_${ORION_ENGINE_BUILD_TYPE}}")
message(STATUS "--------------------------------------------------------------------------------")
message(STATUS "")
