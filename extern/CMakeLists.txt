# ================================================================ glfw
if(NOT EMSCRIPTEN)
    add_subdirectory(glfw)
else()
    add_library(glfw INTERFACE)
    # TODO: Check current way of using GLFW on WebGPU emscripten
    target_link_options(glfw INTERFACE -sUSE_GLFW=3)
endif()

# ================================================================ unique-any
add_subdirectory(unique-any)

# ================================================================ dawn
if(WIN32)
    set(DAWN_USE_WINDOWS_UI OFF)
    if(MINGW)
        message("stay3: Dawn: MinGW and DirectX is not yet compatible (Dec 2026), using Vulkan instead")
        set(DAWN_ENABLE_D3D11 OFF)
        set(DAWN_ENABLE_D3D12 OFF)
        set(DAWN_ENABLE_VULKAN ON)
    endif()
endif()
if(stay3_BUILD_TESTS)
    set(DAWN_BUILD_MONOLITHIC_LIBRARY SHARED)
endif()
# Dawn needs this flag to start pulling its own dependencies
set(DAWN_FETCH_DEPENDENCIES ON)
set(DAWN_BUILD_PROTOBUF OFF)
set(DAWN_BUILD_SAMPLES OFF)
set(TINT_BUILD_CMD_TOOLS OFF)
# We only use Dawn/Tint to compile WGSL, not others
set(TINT_BUILD_SPV_READER OFF)
set(TINT_ENABLE_IR_DUMPING OFF)
set(TINT_BUILD_TESTS OFF)
add_subdirectory(dawn)

# ================================================================ glm
# TODO: glm module is not ready (Dec 2026). Update when they has better module support
add_subdirectory(glm)
target_compile_definitions(
    glm
    PUBLIC GLM_ENABLE_EXPERIMENTAL
    PUBLIC GLM_FORCE_DEPTH_ZERO_TO_ONE
    PUBLIC GLM_FORCE_LEFT_HANDED
)

# ================================================================ entt
# TODO: entt module is in the same state as glm
add_subdirectory(entt)
target_compile_definitions(
    EnTT INTERFACE
    ENTT_NOEXCEPTION
)

# ================================================================ stb
add_subdirectory(stb)

# ================================================================ freetype
add_subdirectory(freetype)

# ================================================================ JoltPhysics
# We cannot link RTTI target to non RTTI target it seems
# So this option needs to be ON
set(CPP_RTTI_ENABLED ON)
set(CPP_EXCEPTION_ENABLED OFF)
set(ENABLE_OBJECT_STREAM OFF)
set(CROSS_PLATFORM_DETERMINISTIC ON)
set(DEBUG_RENDERER_IN_DISTRIBUTION ON)
add_subdirectory(JoltPhysics/Build)

# ================================================================ emscripten
# TODO: Check this, carefully
if(EMSCRIPTEN)
    set(WASM_EXCEPTION_DEPENDENCIES freetype)
    foreach(dep IN LISTS WASM_EXCEPTION_DEPENDENCIES)
        target_compile_options(${dep} PRIVATE -fwasm-exceptions)
        target_link_options(${dep} PRIVATE -fwasm-exceptions)
    endforeach()
endif()
