if(NOT EMSCRIPTEN)
    add_subdirectory(glfw)
else()
    add_library(glfw INTERFACE)
    # TODO: Check current way of using GLFW on WebGPU emscripten
    target_link_options(glfw INTERFACE -sUSE_GLFW=3)
endif()

add_subdirectory(unique-any)

# Dawn needs this flag to start pulling its own dependencies
set(DAWN_FETCH_DEPENDENCIES ON)
set(DAWN_BUILD_SAMPLES OFF)
set(DAWN_BUILD_PROTOBUF OFF)
# We only use Dawn/Tint to compile WGSL, not others
set(TINT_BUILD_CMD_TOOLS OFF)
set(TINT_BUILD_SPV_READER OFF)
set(TINT_ENABLE_IR_DUMPING OFF)
set(TINT_BUILD_TESTS OFF)
add_subdirectory(dawn)

# TODO: module 
add_subdirectory(glm)
target_compile_definitions(
    glm
    PUBLIC GLM_ENABLE_EXPERIMENTAL
    PUBLIC GLM_FORCE_DEPTH_ZERO_TO_ONE
    PUBLIC GLM_FORCE_LEFT_HANDED
)

# TODO: entt has module yay!
add_subdirectory(entt)
target_compile_definitions(
    EnTT INTERFACE
    ENTT_NOEXCEPTION
)

add_subdirectory(stb)

add_subdirectory(freetype)

# We cannot link RTTI target to non RTTI target it seems
# So this option needs to be ON
set(CPP_RTTI_ENABLED ON)
set(CPP_EXCEPTION_ENABLED OFF)
set(ENABLE_OBJECT_STREAM OFF)
set(CROSS_PLATFORM_DETERMINISTIC ON)
add_subdirectory(JoltPhysics/Build)

# TODO: Check this, carefully
if(EMSCRIPTEN)
    set(WASM_EXCEPTION_DEPENDENCIES freetype)
    foreach(dep IN LISTS WASM_EXCEPTION_DEPENDENCIES)
        target_compile_options(${dep} PRIVATE -fwasm-exceptions)
        target_link_options(${dep} PRIVATE -fwasm-exceptions)
    endforeach()
endif()

add_subdirectory(angelscript/angelscript/sdk/angelscript/projects/cmake)
add_subdirectory(angelscript/add_on)
