cmake_minimum_required(VERSION 3.24)

project(Seraph LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

list(APPEND CMAKE_PREFIX_PATH "C:/Users/Mehdi/Downloads/slang-2026.11-windows-x86_64")
list(APPEND CMAKE_PREFIX_PATH "C:/VulkanSDK/1.4.350.0/cmake")

find_package(Vulkan 1.4 REQUIRED)
find_package(SDL3 REQUIRED)
find_package(slang REQUIRED)

add_executable(${PROJECT_NAME})

target_sources(${PROJECT_NAME} PRIVATE 
    "src/Seraph.cpp"
    "src/Seraph.h"
    "src/commonIncludes.h"
    "src/Engine/Logging/Logger.h"
    "src/Engine/Timer/Timer.h"
    "src/Engine/MemoryArena/DataBlock.h"
    "src/Engine/MemoryArena/DataBlock.cpp"
    "src/Engine/MemoryArena/DataBlockNode.h"
    "src/Engine/MemoryArena/DataBlockNode.cpp"
    "src/Engine/MemoryArena/DataBlockTypes.h"
    "src/Engine/MemoryArena/MemoryArena.h"
    "src/Engine/MemoryArena/MemoryArena.cpp"
    "src/Renderer/Renderer.h"
    "src/Renderer/Vulkan/VulkanRenderer.h"
    "src/Renderer/Vulkan/VulkanRenderer.cpp"
    "src/Renderer/Vertex.h"
 "src/Renderer/ShaderData.h" "src/Engine/Entities/Entities.h")

target_include_directories(${PROJECT_NAME} PRIVATE "src")
target_include_directories(${PROJECT_NAME} PRIVATE "Dependencies")

target_link_libraries(${PROJECT_NAME} PRIVATE 
    Vulkan::Vulkan 
    SDL3::SDL3
    slang::slang
)

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    # Copy Slang Runtime Library
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "$<TARGET_FILE:slang::slang>"
    $<TARGET_FILE_DIR:${PROJECT_NAME}>
    
    # Copy SDL3 Runtime Library
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "$<TARGET_FILE:SDL3::SDL3>"
    $<TARGET_FILE_DIR:${PROJECT_NAME}>
    COMMENT "Deploying runtime engine DLLs to execution directory..."

    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:${PROJECT_NAME}>/assets"

    COMMAND ${CMAKE_COMMAND} -E create_symlink
    "${CMAKE_CURRENT_SOURCE_DIR}/assets"
    "$<TARGET_FILE_DIR:${PROJECT_NAME}>/assets"

    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders"

    # 4. Copy ONLY the small slang/shader text files into it natively
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Renderer/Shaders/shader.slang"
    "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders/shader.slang"

)

# 1. Choose where you want to assemble the final standalone game folder
set(GAME_DIST_DIR "${CMAKE_BINARY_DIR}/dist" CACHE PATH "Final game folder location")

# 2. Tell CMake to copy the executable file
install(TARGETS ${PROJECT_NAME} DESTINATION "${GAME_DIST_DIR}")

# 3. Tell CMake to copy your real, physical assets folder (No shortcuts)
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets" DESTINATION "${GAME_DIST_DIR}")

# 4. Tell CMake to copy your external library DLL files
install(FILES "$<TARGET_FILE:slang::slang>" DESTINATION "${GAME_DIST_DIR}")
# If you have SDL3.dll, add it here too!
install(FILES "$<TARGET_FILE:SDL3::SDL3>" DESTINATION "${GAME_DIST_DIR}")


# Find the RenderDoc executable on the host system
find_program(RENDERDOC_EXE renderdoccmd PATHS 
    "C:/Program Files/RenderDoc"
    "/usr/bin"
    "/usr/local/bin"
)

if(RENDERDOC_EXE)
    # Replace 'MyVulkanEngine' with the actual name of your add_executable target
    add_custom_target(launch-renderdoc
        COMMAND ${RENDERDOC_EXE} capture "$<TARGET_FILE_DIR:${PROJECT_NAME}>"
        DEPENDS ${PROJECT_NAME}
        COMMENT "Launching RenderDoc to capture frame..."
    )
else()
    message(STATUS "RenderDoc executable not found. 'launch-renderdoc' target disabled.")
endif()

