cmake_minimum_required(VERSION 3.19)
project(Engine_C C)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Symlink compile_commands.json to project root for clangd/LSP
file(REMOVE "${CMAKE_SOURCE_DIR}/compile_commands.json")
cmake_language(DEFER CALL file CREATE_LINK
    "${CMAKE_BINARY_DIR}/compile_commands.json"
    "${CMAKE_SOURCE_DIR}/compile_commands.json"
    SYMBOLIC)

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(Vulkan REQUIRED)
find_package(glfw3 REQUIRED)
find_program(GLSLC glslc REQUIRED)

add_executable(Engine_C
    src/main.c
    src/app.c
    src/device.c
    src/input.c
    src/window.c
    src/pipeline.c
    src/swapchain.c
    src/loadObjects.c
)

target_include_directories(Engine_C PRIVATE include)

target_link_libraries(Engine_C
    PRIVATE 
    Vulkan::Vulkan 
    glfw
    cglm
    m
)

find_program(GLSLC glslc REQUIRED)

set(SHADER_DIR ${CMAKE_SOURCE_DIR}/shaders)
set(SHADER_OUTPUT_DIR ${CMAKE_BINARY_DIR}/shaders)

file(MAKE_DIRECTORY ${SHADER_OUTPUT_DIR})

set(SHADERS
    ${SHADER_DIR}/shader.vert
    ${SHADER_DIR}/shader.frag
)

foreach(SHADER ${SHADERS})
    get_filename_component(SHADER_NAME ${SHADER} NAME)
    get_filename_component(SHADER_EXT  ${SHADER} LAST_EXT)
    string(REPLACE "." "" SHADER_EXT ${SHADER_EXT})

    set(SPV_OUTPUT ${SHADER_OUTPUT_DIR}/${SHADER_EXT}.spv)

    add_custom_command(
        OUTPUT  ${SPV_OUTPUT}
        COMMAND ${GLSLC} ${SHADER} -o ${SPV_OUTPUT}
        DEPENDS ${SHADER}
        COMMENT "Compiling ${SHADER_NAME} -> ${SHADER_EXT}.spv"
    )

    list(APPEND SPV_SHADERS ${SPV_OUTPUT})
endforeach()

add_custom_target(Shaders ALL DEPENDS ${SPV_SHADERS})

add_dependencies(${PROJECT_NAME} Shaders)

