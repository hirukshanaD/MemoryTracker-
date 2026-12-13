cmake_minimum_required(VERSION 3.20)

project(MemoryTracker
    VERSION 0.1
    LANGUAGES CXX
)

# ==========================================
# C++20 Configuration
# ==========================================

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ==========================================
# Thread Support
# ==========================================

find_package(Threads REQUIRED)

# ==========================================
# Core Static Library
# ==========================================

add_library(MemoryTrackerCore STATIC
    src/cli/consoleMenu.cpp
    src/cli/consolePrinter.cpp
    src/platform/windows/WindowsDrive.cpp
    src/core/scanDir.cpp
    src/core/scanTemp.cpp
    src/core/scanDuplicate.cpp
    # Add these when implemented:
    # src/core/DriveManager.cpp
    # src/core/DiskScanner.cpp
    # src/core/FileAnalyzer.cpp
)

# ==========================================
# Include Directories
# ==========================================

target_include_directories(MemoryTrackerCore PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# ==========================================
# Windows API Libraries
# ==========================================

if(WIN32)
    target_compile_definitions(MemoryTrackerCore PUBLIC
        UNICODE
        _UNICODE
        WIN32_LEAN_AND_MEAN
        NOMINMAX
    )

    target_link_libraries(MemoryTrackerCore PRIVATE
        kernel32
        shell32
        ole32
        advapi32
        bcrypt
    )
endif()

# ==========================================
# Standard C++ Thread Support
# ==========================================

target_link_libraries(MemoryTrackerCore PUBLIC
    Threads::Threads
)

# ==========================================
# Executable
# ==========================================

add_executable(${PROJECT_NAME}
    src/cli/main.cpp
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    MemoryTrackerCore
)

# ==========================================
# Output Directory
# ==========================================

set_target_properties(${PROJECT_NAME} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin"
)

# ==========================================
# Compiler Warnings
# ==========================================

if(MSVC)
    target_compile_options(MemoryTrackerCore PRIVATE
        /W4
    )
else()
    target_compile_options(MemoryTrackerCore PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )
endif()