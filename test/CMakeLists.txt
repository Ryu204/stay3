cmake_minimum_required(VERSION 4.5 FATAL_ERROR)

project(stay3-test LANGUAGES CXX)

include(FetchContent)
FetchContent_Declare(
    Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v3.16.1
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(Catch2)
# It seems Catch with C++ 14 does not support string_view properly
# https://github.com/catchorg/Catch2/issues/2046
target_compile_features(Catch2::Catch2 PRIVATE cxx_std_17)
target_compile_features(Catch2::Catch2WithMain PRIVATE cxx_std_17)
if(EMSCRIPTEN)
    target_compile_options(Catch2::Catch2 PUBLIC -fwasm-exceptions)
endif()

include(CTest)

add_library(test-helper)
target_sources(test-helper
    PUBLIC FILE_SET my_modules_source TYPE CXX_MODULES FILES
    core/test_helper.cppm
)
target_compile_features(test-helper PUBLIC cxx_std_23)
target_link_libraries(test-helper PUBLIC stay3 Catch2::Catch2)

function(add_test_assets_copy_target)
    set(assets_src "${CMAKE_CURRENT_SOURCE_DIR}/assets")
    set(dst_dir "$<TARGET_FILE_DIR:test-helper>")
    set(assets_stamp "${CMAKE_CURRENT_BINARY_DIR}/test-assets.stamp")

    file(GLOB_RECURSE assets_files CONFIGURE_DEPENDS "${assets_src}/*")

    if(EMSCRIPTEN)
        find_package(Python3 REQUIRED COMPONENTS Interpreter)

        if(NOT EMSCRIPTEN_ROOT_PATH)
            message(FATAL_ERROR "EMSCRIPTEN_ROOT_PATH is not defined")
        endif()

        set(file_packager
            "${EMSCRIPTEN_ROOT_PATH}/tools/file_packager.py"
        )

        if(NOT EXISTS "${file_packager}")
            message(FATAL_ERROR "Emscripten file_packager.py not found")
        endif()

        add_custom_command(
            OUTPUT "${assets_stamp}"
            COMMAND "${CMAKE_COMMAND}" -E make_directory "${dst_dir}"
            COMMAND "${Python3_EXECUTABLE}" "${file_packager}"
            "${dst_dir}/assets.data"
            --preload "${assets_src}@/assets"
            "--js-output=${dst_dir}/assets.js"
            "--quiet"
            COMMAND "${CMAKE_COMMAND}" -E touch "${assets_stamp}"
            DEPENDS test-helper ${assets_files} "${file_packager}"
            COMMENT "Packaging test assets for Emscripten"
        )
    else()
        add_custom_command(
            OUTPUT "${assets_stamp}"
            COMMAND "${CMAKE_COMMAND}" -E copy_directory_if_newer "${assets_src}" "${dst_dir}/assets"
            COMMAND "${CMAKE_COMMAND}" -E touch "${assets_stamp}"
            DEPENDS test-helper ${assets_files}
            COMMENT "Copying test assets to ${dst_dir}/assets"
        )
    endif()

    add_custom_target(copy-test-assets ALL DEPENDS "${assets_stamp}")
endfunction()
add_test_assets_copy_target()

function(add_custom_test TEST_NAME SOURCE_FILE LIBS ARGS)
    add_executable(${TEST_NAME} ${SOURCE_FILE})
    target_link_libraries(${TEST_NAME} PRIVATE test-helper ${LIBS})
    target_compile_features(${TEST_NAME} PRIVATE cxx_std_26)
    set_target_properties(${TEST_NAME} PROPERTIES
        CXX_EXTENSIONS OFF
        COMPILE_WARNING_AS_ERROR ON
    )

    if(MSVC)
        target_compile_options(${TEST_NAME} PRIVATE /W4)
    else()
        target_compile_options(${TEST_NAME} PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    if(EMSCRIPTEN)
        set(TEST_SHELL_FILE ${CMAKE_CURRENT_SOURCE_DIR}/web/test-shell.html)
        set_target_properties(${TEST_NAME} PROPERTIES SUFFIX ".html" LINK_DEPENDS ${TEST_SHELL_FILE})
        target_link_options(${TEST_NAME} PRIVATE
            --shell-file ${TEST_SHELL_FILE}
            -sFORCE_FILESYSTEM
            -sEXIT_RUNTIME=1
            -sASSERTIONS=2
        )
        add_test(NAME ${TEST_NAME} COMMAND node ${CMAKE_CURRENT_SOURCE_DIR}/web/index.js -d ${CMAKE_CURRENT_BINARY_DIR} -i ${TEST_NAME}.html ${ARGS})
    else()
        add_test(NAME ${TEST_NAME} COMMAND ${TEST_NAME} ${ARGS})
        if(WIN32)
            add_custom_command(TARGET ${TEST_NAME} POST_BUILD
                # Copy statically linked shared libs
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                $<TARGET_RUNTIME_DLLS:${TEST_NAME}>
                $<TARGET_FILE_DIR:${TEST_NAME}>
                # Copy dynamically loaded libs
                # Note: Dawn only load built dynamic libs if they sit in the same directory 
                COMMAND xcopy /D /Y /Q /I
                "$<SHELL_PATH:$<TARGET_FILE_DIR:stay3>>\\*.dll"
                "$<SHELL_PATH:$<TARGET_FILE_DIR:${TEST_NAME}>>"
                >nul
            )
        endif()
    endif()
endfunction()

add_custom_test(core-time core/time.test.cpp "Catch2::Catch2WithMain" "")
add_custom_test(core-vector core/vector.test.cpp "Catch2::Catch2WithMain" "")
add_custom_test(core-matrix core/matrix.test.cpp "Catch2::Catch2WithMain;glm" "")
add_custom_test(core-quaternion core/quaternion.test.cpp "Catch2::Catch2WithMain;glm" "")
add_custom_test(core-transform core/transform.test.cpp "Catch2::Catch2WithMain" "")
add_custom_test(core-id-generator core/id_generator.test.cpp "Catch2::Catch2WithMain" "")
add_custom_test(core-signal core/signal.test.cpp "Catch2::Catch2WithMain" "")
add_custom_test(core-file core/file.test.cpp "Catch2::Catch2WithMain" "")
add_custom_test(core-color core/color.test.cpp "Catch2::Catch2WithMain" "")
add_custom_test(core-any-map core/any_map.test.cpp "Catch2::Catch2WithMain" "")

add_custom_test(node-node node/node.test.cpp "Catch2::Catch2WithMain" "")
add_custom_test(node-node-ecs node/node_ecs.test.cpp "Catch2::Catch2WithMain" "")

add_custom_test(input-event input/event.test.cpp "Catch2::Catch2WithMain" "")
add_custom_test(input-keyboard input/keyboard.test.cpp "Catch2::Catch2WithMain" "")

add_custom_test(graphics-glfw-window graphics/glfw_window.test.cpp "Catch2::Catch2WithMain" "")
add_custom_test(graphics-mesh-builder graphics/mesh_builder.test.cpp "Catch2::Catch2WithMain" "")
add_custom_test(graphics-camera graphics/camera.test.cpp "Catch2::Catch2WithMain" "")

add_custom_test(ecs-ecs-registry ecs/ecs_registry.test.cpp "Catch2::Catch2WithMain" "")
add_custom_test(ecs-ecs-registry-advanced ecs/ecs_registry_advanced.test.cpp "Catch2::Catch2WithMain" "")
add_custom_test(ecs-entities-holder ecs/entities_holder.test.cpp "Catch2::Catch2WithMain" "")
add_custom_test(ecs-system-data ecs/system_data.test.cpp "Catch2::Catch2WithMain" "")
add_custom_test(ecs-system-manager ecs/system_manager.test.cpp "Catch2::Catch2WithMain" "")
add_custom_test(ecs-dependency ecs/dependency.test.cpp "Catch2::Catch2WithMain" "")
add_custom_test(ecs-component-ref ecs/component_ref.test.cpp "Catch2::Catch2WithMain" "")
add_custom_test(ecs-entity ecs/entity.test.cpp "Catch2::Catch2WithMain" "")

add_custom_test(systems-global-transform systems/global_transform.test.cpp "Catch2::Catch2WithMain" "")
add_custom_test(systems-global-transform-advanced systems/global_transform_advanced.test.cpp "Catch2::Catch2WithMain" "")
add_custom_test(systems-render-system systems/render_system.test.cpp "Catch2::Catch2WithMain" "")

add_custom_test(physics-world physics/world.test.cpp "Catch2::Catch2WithMain" "")

add_custom_test(systems-script-angelscript-smoke-test systems/script/angelscript/smoke_test.test.cpp "Catch2::Catch2WithMain" "")
add_custom_test(systems-script-angelscript-vector systems/script/angelscript/vector.as.test.cpp "Catch2::Catch2WithMain" "")
add_custom_test(systems-script-angelscript-assertion systems/script/angelscript/assertion.test.cpp "Catch2::Catch2WithMain" "")
