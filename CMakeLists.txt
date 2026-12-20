cmake_minimum_required(VERSION 3.31 FATAL_ERROR)

project(stay3 VERSION 0.1 LANGUAGES CXX)

option(stay3_BUILD_TESTS "Build tests" OFF)
option(stay3_BUILD_EXAMPLES "Build examples" OFF)

add_subdirectory(extern)

add_library(stay3)

target_sources(stay3
    PUBLIC FILE_SET my_modules_source TYPE CXX_MODULES FILES

    src/main.cppm

    src/program/mod.cppm
    src/program/config.cppm
    src/program/app.cppm
    src/program/app_launcher.cppm

    src/graphics/core/mod.cppm
    src/graphics/core/error.cppm
    src/graphics/core/vertex.cppm
    src/graphics/core/glfw_window.cppm
    src/graphics/core/camera.cppm
    src/graphics/core/material.cppm
    src/graphics/core/texture.cppm
    src/graphics/core/rendered_mesh.cppm
    src/graphics/core/mesh_builder.cppm
    src/graphics/text/mod.cppm
    src/graphics/text/font.cppm
    src/graphics/text/text.cppm
    src/graphics/mod.cppm

    src/core/mod.cppm
    src/core/error.cppm
    src/core/time.cppm
    src/core/vector.cppm
    src/core/quaternion.cppm
    src/core/transform.cppm
    src/core/matrix.cppm
    src/core/math_ops.cppm
    src/core/math.cppm
    src/core/id_generator.cppm
    src/core/signal.cppm
    src/core/logger.cppm
    src/core/file.cppm
    src/core/color.cppm
    src/core/variant_helper.cppm
    src/core/rect.cppm
    src/core/any_map.cppm

    src/input/mod.cppm
    src/input/event.cppm
    src/input/keyboard.cppm

    src/node/mod.cppm
    src/node/node.cppm
    src/node/tree_context.cppm

    src/ecs/mod.cppm
    src/ecs/entity.cppm
    src/ecs/ecs_registry.cppm
    src/ecs/entities_holder.cppm
    src/ecs/system_data.cppm
    src/ecs/system_wrapper.cppm
    src/ecs/system_manager.cppm
    src/ecs/component.cppm
    src/ecs/dependency.cppm
    src/ecs/component_ref.cppm

    src/physics/physics_debug.cppm

    src/physics/mod.cppm
    src/physics/world.cppm
    src/physics/contact_listener.cppm
    src/physics/rigidbody.cppm
    src/physics/properties.cppm
    src/physics/collider.cppm
    src/physics/convert.cppm

    src/systems/mod.cppm
    src/systems/runtime_info.cppm

    src/systems/transform/global_transform.cppm

    src/systems/render/priv/mod.cppm
    src/systems/render/render_system.cppm
    src/systems/render/priv/components.cppm
    src/systems/render/priv/init_result.cppm
    src/systems/render/config.cppm
    src/systems/render/priv/pipeline.cppm
    src/systems/render/priv/bind_group_layouts.cppm
    src/systems/render/priv/render_pass.cppm
    src/systems/render/priv/material.cppm
    src/systems/render/priv/texture_subsystem.cppm
    src/systems/render/priv/material_subsystem.cppm
    src/systems/render/priv/mesh_subsystem.cppm
    src/systems/render/priv/wait.cppm

    src/systems/text/text_system.cppm
    src/systems/text/priv/mod.cppm
    src/systems/text/priv/font_state.cppm
    src/systems/text/priv/font_atlas.cppm
    src/systems/text/priv/text_state.cppm

    src/systems/physics/physics_system.cppm

    src/systems/scripts/script_system.cppm
    src/systems/scripts/script_component.cppm
    src/systems/scripts/script_database.cppm
    src/systems/scripts/error.cppm
    src/systems/scripts/script_langs.cppm
    src/systems/scripts/script_manager.cppm

    # src/systems/scripts/lua/lua_system.cppm
    # src/systems/scripts/lua/global_fields.cppm

    src/systems/scripts/angelscript/angelscript_system.cppm
    src/systems/scripts/angelscript/ops_check.cppm
    src/systems/scripts/angelscript/engine.cppm
    src/systems/scripts/angelscript/objects.cppm
    src/systems/scripts/angelscript/entity_scripts_runner.cppm
    src/systems/scripts/angelscript/lifecycle_method.cppm
    src/systems/scripts/angelscript/script_info.cppm
    src/systems/scripts/angelscript/assertion.cppm
    src/systems/scripts/angelscript/register/entity.as.cppm
    src/systems/scripts/angelscript/register/logger.as.cppm
    src/systems/scripts/angelscript/register/all.cppm
    src/systems/scripts/angelscript/register/tree_context.as.cppm
    src/systems/scripts/angelscript/register/register_type.cppm
    src/systems/scripts/angelscript/register/primitives.cppm
    src/systems/scripts/angelscript/register/transform.as.cppm
    src/systems/scripts/angelscript/register/vector.as.cppm
    src/systems/scripts/angelscript/register/assertion.as.cppm

    PRIVATE

    src/program/app.cpp

    src/graphics/core/glfw_window.cpp

    src/core/time.cpp
    src/core/transform.cpp

    src/node/node.cpp

    src/ecs/entity.cpp

    src/systems/transform/global_transform.cpp
    src/systems/render/priv/init_result.cpp
    src/systems/render/priv/pipeline.cpp
    src/systems/render/render_system.cpp
    src/systems/text/priv/font_atlas.cpp
)

set_target_properties(stay3
    PROPERTIES CXX_EXTENSIONS OFF
)
target_compile_features(stay3 PRIVATE cxx_std_26)
# TODO: modularize into different functionalities instead of monolithic
target_link_libraries(
    stay3 PRIVATE
    EnTT::EnTT
    freetype
    glfw
    glm::glm
    mcpp::unique-any
    stb
    angelscript-with-addons
)
target_link_libraries(
    stay3 PUBLIC
    # TODO: Public link is unfortunate, but currently this is the only way for consumer
    # to import the root module (compile options mismatch problem). See:
    # https://gitlab.kitware.com/cmake/cmake/-/work_items/28378
    Jolt::Jolt
)
function(copy_ipo_options from to)
    set(props INTERPROCEDURAL_OPTIMIZATION)

    if(CMAKE_CONFIGURATION_TYPES)
        set(configs ${CMAKE_CONFIGURATION_TYPES})
    elseif(CMAKE_BUILD_TYPE)
        set(configs "${CMAKE_BUILD_TYPE}")
    endif()

    foreach(config IN LISTS configs)
        string(TOUPPER "${config}" config)
        list(APPEND props "INTERPROCEDURAL_OPTIMIZATION_${config}")
    endforeach()

    foreach(prop IN LISTS props)
        get_property(is_set TARGET "${from}" PROPERTY "${prop}" SET)
        if(is_set)
            get_property(value TARGET "${from}" PROPERTY "${prop}")
            set_property(TARGET "${to}" PROPERTY "${prop}" "${value}")
        endif()
    endforeach()
endfunction()
copy_ipo_options(Jolt::Jolt stay3)

if(EMSCRIPTEN)
    if(NOT CMAKE_CXX_STDLIB_MODULES_JSON)
        message(
            FATAL_ERROR "Emscripten does not set CMAKE_CXX_STDLIB_MODULES_JSON (bug)."
            "It should be fixed soon TM.For now, we should define dummy CMAKE_CXX_MODULE_STD."
        )
    endif()
    target_compile_options(stay3 PRIVATE -fwasm-exceptions -flto)
    target_link_options(stay3 PRIVATE
        # Neccessary
        # None that is PRIVATE so far
        # Performance
        -flto --closure 2
    )
    # Options that have to be public otherwise the build or runtime will fail
    # Last checked: version 7.0.5
    target_link_options(stay3 PUBLIC
        -sALLOW_MEMORY_GROWTH
        -fwasm-exceptions
        -sJSPI
    )
    target_link_libraries(stay3 PRIVATE dawn::emdawnwebgpu_cpp)
else()
    target_link_libraries(stay3 PRIVATE dawn::webgpu_dawn webgpu_glfw dawn_native)
endif()

# Copy SOURCE_DIR to new place so its relative path from TARGET executable will be DESTINATION_DIR
function(stay3_add_assets TARGET SOURCE_DIR DESTINATION_DIR)
    if(EMSCRIPTEN)
        target_link_options(${TARGET} PRIVATE --preload-file=${SOURCE_DIR}@${DESTINATION_DIR})
    else()
        # Generate list of files to copy
        file(GLOB_RECURSE SOURCE_FILES RELATIVE "${SOURCE_DIR}" CONFIGURE_DEPENDS "${SOURCE_DIR}/*")
        foreach(FILE IN LISTS SOURCE_FILES)
            set(SRC "${SOURCE_DIR}/${FILE}")
            set(DST "$<TARGET_FILE_DIR:${TARGET}>/${DESTINATION_DIR}/${FILE}")
            add_custom_command(TARGET ${TARGET} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different "${SRC}" "${DST}"
                COMMENT "Copying asset: ${SRC} -> ${DST}")
        endforeach()
    endif()
endfunction()

# Adds extra configuration for application using stay3
function(stay3_app_target TARGET)
    stay3_add_assets(${TARGET} "${CMAKE_SOURCE_DIR}/assets" "assets/stay3")
endfunction()

if(stay3_BUILD_TESTS)
    add_subdirectory(test)
    set_target_properties(stay3 PROPERTIES COMPILE_WARNING_AS_ERROR ON)
    if(CMAKE_CXX_COMPILER_ID MATCHES GNU)
        target_compile_options(stay3 PRIVATE -Wno-expose-global-module-tu-local)
    endif()
endif()

if(stay3_BUILD_EXAMPLES)
    add_subdirectory(example)
endif()
