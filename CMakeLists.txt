cmake_minimum_required(VERSION 3.23)

project(gem LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Vulkan REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(glslang CONFIG REQUIRED)
find_package(assimp CONFIG REQUIRED)
find_package(VulkanMemoryAllocator CONFIG REQUIRED)
find_package(Ktx CONFIG REQUIRED)
add_subdirectory(thirdParty/imgui)

file(GLOB_RECURSE MY_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)

add_library(gem ${MAI_LIB_TYPE} ${MY_SOURCES})
add_library(gem::gem ALIAS gem)

target_compile_definitions("${CMAKE_PROJECT_NAME}" PUBLIC RESOURCES_PATH="${CMAKE_CURRENT_SOURCE_DIR}/resources/")
target_compile_definitions("${CMAKE_PROJECT_NAME}" PUBLIC SHADERS_PATH="${CMAKE_CURRENT_SOURCE_DIR}/shaders/")
target_compile_definitions("${CMAKE_PROJECT_NAME}" PUBLIC CURRENT_DIR="${CMAKE_CURRENT_SOURCE_DIR}/")

target_include_directories(gem
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/thirdParty/imgui"
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
		)

target_link_libraries(gem
    PUBLIC
		glfw
		Vulkan::Vulkan
		GPUOpen::VulkanMemoryAllocator
		glslang::glslang 
		glslang::SPIRV 
		KTX::ktx
		KTX::astcenc-avx2-static
		assimp::assimp
		imgui
)

add_subdirectory(gpugems/natural_effects/effective_water_simulation)
add_subdirectory(gpugems/lightmodels)
add_subdirectory(graphics_stuff/basic_pbr)
add_subdirectory(graphics_stuff/msaa)
