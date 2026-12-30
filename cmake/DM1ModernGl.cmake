# Optional geometric DM1 GPU prototype. This is separate from firestaff_m11
# and never changes the authenticated classic presentation path.
target_sources(firestaff_m11 PRIVATE
    src/engine/dm1_modern_backend_registry.c
    src/engine/dm1_modern_scene_bridge.c)

# Reviewed V2.2 texture bridge remains independent of the GL backend and M11.
add_library(firestaff_dm1_modern_reviewed STATIC
    src/engine/dm1_modern_reviewed_assets.c
    src/engine/dm1_modern_pbr_assets.c
    src/dm1v2/dm1_v22_asset_pipeline.c)
target_include_directories(firestaff_dm1_modern_reviewed PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(firestaff_dm1_modern_reviewed PUBLIC firestaff_v2)
firestaff_link_zlib(firestaff_dm1_modern_reviewed PUBLIC)
target_link_libraries(firestaff_m11 PUBLIC firestaff_dm1_modern_reviewed)

if(BUILD_TESTING)
    add_executable(test_dm1_modern_scene
        tests/test_dm1_modern_scene.c
        src/engine/dm1_modern_scene.c)
    target_include_directories(test_dm1_modern_scene PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include)
    if(UNIX)
        target_link_libraries(test_dm1_modern_scene PRIVATE m)
    endif()
    add_test(NAME dm1_modern_scene COMMAND test_dm1_modern_scene)
    set_tests_properties(dm1_modern_scene PROPERTIES
        LABELS "dm1;modern;render")

  if(FIRESTAFF_HAS_ZLIB)
    add_executable(test_dm1_modern_pbr_assets
        tests/test_dm1_modern_pbr_assets.c
        src/engine/dm1_modern_scene.c)
    target_include_directories(test_dm1_modern_pbr_assets PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(test_dm1_modern_pbr_assets PRIVATE
        firestaff_dm1_modern_reviewed m)
    add_test(NAME dm1_modern_pbr_assets COMMAND test_dm1_modern_pbr_assets)
    set_tests_properties(dm1_modern_pbr_assets PROPERTIES
        LABELS "dm1;modern;assets")
  endif()

    add_executable(test_dm1_modern_creature_signal
        tests/test_dm1_modern_creature_signal.c
        src/engine/dm1_modern_creature_signal.c)
    target_include_directories(test_dm1_modern_creature_signal PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include)
    add_test(NAME dm1_modern_creature_signal COMMAND test_dm1_modern_creature_signal)
    set_tests_properties(dm1_modern_creature_signal PROPERTIES
        LABELS "dm1;modern;creature")

    add_executable(test_dm1_modern_atmosphere
        tests/test_dm1_modern_atmosphere.c
        src/engine/dm1_modern_scene.c)
    target_include_directories(test_dm1_modern_atmosphere PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(test_dm1_modern_atmosphere PRIVATE m)
    add_test(NAME dm1_modern_atmosphere COMMAND test_dm1_modern_atmosphere)
    set_tests_properties(dm1_modern_atmosphere PROPERTIES
        LABELS "dm1;modern;render")

    add_executable(test_dm1_modern_exposure
        tests/test_dm1_modern_exposure.c
        src/engine/dm1_modern_scene.c)
    target_include_directories(test_dm1_modern_exposure PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(test_dm1_modern_exposure PRIVATE m)
    add_test(NAME dm1_modern_exposure COMMAND test_dm1_modern_exposure)
    set_tests_properties(dm1_modern_exposure PROPERTIES
        LABELS "dm1;modern;render")

    add_executable(test_dm1_modern_tonemap_extreme
        tests/test_dm1_modern_tonemap_extreme.c
        src/engine/dm1_modern_scene.c)
    target_include_directories(test_dm1_modern_tonemap_extreme PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(test_dm1_modern_tonemap_extreme PRIVATE m)
    add_test(NAME dm1_modern_tonemap_extreme
        COMMAND test_dm1_modern_tonemap_extreme)
    set_tests_properties(dm1_modern_tonemap_extreme PROPERTIES
        LABELS "dm1;modern;render")

    add_executable(test_dm1_modern_bloom_gaussian
        tests/test_dm1_modern_bloom_gaussian.c
        src/engine/dm1_modern_scene.c)
    target_include_directories(test_dm1_modern_bloom_gaussian PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(test_dm1_modern_bloom_gaussian PRIVATE m)
    add_test(NAME dm1_modern_bloom_gaussian
        COMMAND test_dm1_modern_bloom_gaussian)
    set_tests_properties(dm1_modern_bloom_gaussian PROPERTIES
        LABELS "dm1;modern;render")

    add_executable(test_dm1_modern_object_materials
        tests/test_dm1_modern_object_materials.c
        src/engine/dm1_modern_scene.c)
    target_include_directories(test_dm1_modern_object_materials PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(test_dm1_modern_object_materials PRIVATE m)
    add_test(NAME dm1_modern_object_materials
        COMMAND test_dm1_modern_object_materials)
    set_tests_properties(dm1_modern_object_materials PROPERTIES
        LABELS "dm1;modern;render")

    add_executable(test_dm1_modern_specular_environment
        tests/test_dm1_modern_specular_environment.c
        src/engine/dm1_modern_scene.c)
    target_include_directories(test_dm1_modern_specular_environment PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(test_dm1_modern_specular_environment PRIVATE m)
    add_test(NAME dm1_modern_specular_environment
        COMMAND test_dm1_modern_specular_environment)
    set_tests_properties(dm1_modern_specular_environment PROPERTIES
        LABELS "dm1;modern;render")

    add_executable(test_dm1_modern_temporal_fast
        tests/test_dm1_modern_temporal_fast.c
        src/engine/dm1_modern_scene.c)
    target_include_directories(test_dm1_modern_temporal_fast PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(test_dm1_modern_temporal_fast PRIVATE m)
    add_test(NAME dm1_modern_temporal_fast COMMAND test_dm1_modern_temporal_fast)
    set_tests_properties(dm1_modern_temporal_fast PROPERTIES
        LABELS "dm1;modern;render")

  if(FIRESTAFF_HAS_ZLIB)
    add_executable(test_dm1_modern_reviewed_assets
        tests/test_dm1_modern_reviewed_assets.c
        src/engine/dm1_modern_scene.c
        src/engine/dm1_modern_scene_bridge.c)
    target_include_directories(test_dm1_modern_reviewed_assets PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(test_dm1_modern_reviewed_assets PRIVATE
        firestaff_dm1_modern_reviewed m)
    add_test(NAME dm1_modern_reviewed_assets COMMAND test_dm1_modern_reviewed_assets)
    set_tests_properties(dm1_modern_reviewed_assets PROPERTIES
        LABELS "dm1;modern;assets")
  endif()

    add_executable(test_dm1_modern_bridge
        tests/test_dm1_modern_bridge.c
        src/engine/dm1_modern_scene.c
        src/engine/dm1_modern_scene_bridge.c)
    target_include_directories(test_dm1_modern_bridge PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(test_dm1_modern_bridge PRIVATE firestaff_v2 m)
    add_test(NAME dm1_modern_bridge COMMAND test_dm1_modern_bridge)
    set_tests_properties(dm1_modern_bridge PROPERTIES
        LABELS "dm1;modern;render")

    add_executable(test_dm1_modern_taa_jitter
        tests/test_dm1_modern_taa_jitter.c
        src/engine/dm1_modern_scene.c)
    target_include_directories(test_dm1_modern_taa_jitter PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(test_dm1_modern_taa_jitter PRIVATE m)
    add_test(NAME dm1_modern_taa_jitter COMMAND test_dm1_modern_taa_jitter)
    set_tests_properties(dm1_modern_taa_jitter PROPERTIES LABELS "dm1;modern;render")

    add_executable(test_dm1_modern_backend_registry
        tests/test_dm1_modern_backend_registry.c
        src/engine/dm1_modern_backend_registry.c)
    target_include_directories(test_dm1_modern_backend_registry PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include)
    add_test(NAME dm1_modern_backend_registry COMMAND test_dm1_modern_backend_registry)
    set_tests_properties(dm1_modern_backend_registry PROPERTIES
        LABELS "dm1;modern;gpu")
endif()

if(TARGET SDL3::SDL3)
    # The CSB scene draws the same jointed bodies. They load pictures and
    # models only, so CSB can use them on a computer without OpenGL files.
    add_library(firestaff_modern_creature_body STATIC
        src/engine/dm1_modern_creature_skin.c
        src/engine/dm1_modern_creature_sculpt.c)
    target_compile_definitions(firestaff_modern_creature_body PRIVATE
        FIRESTAFF_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    target_include_directories(firestaff_modern_creature_body PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(firestaff_modern_creature_body PUBLIC SDL3::SDL3)
    if(NOT MSVC)
        target_link_libraries(firestaff_modern_creature_body PUBLIC m)
    endif()
endif()

find_package(OpenGL QUIET)
if(TARGET SDL3::SDL3 AND OpenGL_FOUND)
    add_library(firestaff_dm1_modern_gl STATIC
        src/engine/dm1_modern_gl.c
        src/engine/dm1_modern_gl_adapter.c
        src/engine/dm2_modern_gl.c
        src/engine/dm2_modern_bodies.c)
    target_compile_definitions(firestaff_dm1_modern_gl PRIVATE
        FIRESTAFF_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    target_include_directories(firestaff_dm1_modern_gl PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(firestaff_dm1_modern_gl PUBLIC SDL3::SDL3 firestaff_mummy_mesh
        firestaff_modern_creature_body firestaff_dm1_modern_creature_mesh)
    target_link_libraries(firestaff PRIVATE firestaff_dm1_modern_gl)
    target_compile_definitions(firestaff PRIVATE FIRESTAFF_DM1_MODERN_GL_AVAILABLE=1)

    if(BUILD_TESTING)
        add_executable(test_dm1_modern_mesh_shadows
            tests/test_dm1_modern_mesh_shadows.c
            src/engine/dm1_modern_scene.c)
        target_link_libraries(test_dm1_modern_mesh_shadows PRIVATE
            firestaff_dm1_modern_gl SDL3::SDL3)
        if(NOT MSVC)
            target_link_libraries(test_dm1_modern_mesh_shadows PRIVATE m)
        endif()
        add_test(NAME dm1_modern_mesh_shadows COMMAND test_dm1_modern_mesh_shadows)
        set_tests_properties(dm1_modern_mesh_shadows PROPERTIES
            LABELS "dm1;modern;gpu;geometry" SKIP_RETURN_CODE 77
            ENVIRONMENT "SDL_VIDEODRIVER=offscreen")

        add_executable(test_dm2_modern_gl tests/test_dm2_modern_gl.c)
        target_link_libraries(test_dm2_modern_gl PRIVATE
            firestaff_dm1_modern_gl SDL3::SDL3)
        add_test(NAME dm2_modern_gl COMMAND test_dm2_modern_gl)
        set_tests_properties(dm2_modern_gl PROPERTIES
            LABELS "dm2;modern;gpu" SKIP_RETURN_CODE 77
            ENVIRONMENT "SDL_VIDEODRIVER=offscreen")

        add_executable(test_dm1_modern_shadow_softness
            tests/test_dm1_modern_shadow_softness.c
            src/engine/dm1_modern_scene.c)
        target_include_directories(test_dm1_modern_shadow_softness PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/include)
        target_link_libraries(test_dm1_modern_shadow_softness PRIVATE
            firestaff_dm1_modern_gl SDL3::SDL3 m)
        add_test(NAME dm1_modern_shadow_softness COMMAND test_dm1_modern_shadow_softness)
        set_tests_properties(dm1_modern_shadow_softness PROPERTIES
            LABELS "dm1;modern;gpu" SKIP_RETURN_CODE 77)

        add_executable(test_dm1_modern_gl
            tests/test_dm1_modern_gl.c
            src/engine/dm1_modern_scene.c)
        target_include_directories(test_dm1_modern_gl PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/include)
        target_link_libraries(test_dm1_modern_gl PRIVATE
            firestaff_dm1_modern_gl firestaff_dm1_modern_hdri SDL3::SDL3)
        if(NOT MSVC)
            target_link_libraries(test_dm1_modern_gl PRIVATE m)
        endif()
        add_test(NAME dm1_modern_gl_smoke COMMAND test_dm1_modern_gl)
        set_tests_properties(dm1_modern_gl_smoke PROPERTIES
            LABELS "dm1;modern;gpu" SKIP_RETURN_CODE 77)
        add_executable(test_dm1_modern_supersampling
            tests/test_dm1_modern_supersampling.c
            src/engine/dm1_modern_scene.c)
        target_link_libraries(test_dm1_modern_supersampling PRIVATE
            firestaff_dm1_modern_gl SDL3::SDL3)
        if(NOT MSVC)
            target_link_libraries(test_dm1_modern_supersampling PRIVATE m)
        endif()
        add_test(NAME dm1_modern_supersampling COMMAND test_dm1_modern_supersampling)
        set_tests_properties(dm1_modern_supersampling PROPERTIES
            LABELS "dm1;modern;gpu;geometry" SKIP_RETURN_CODE 77
            ENVIRONMENT "SDL_VIDEODRIVER=offscreen")
        add_executable(test_dm1_modern_virtual_boundary_gl
            tests/test_dm1_modern_virtual_boundary_gl.c
            src/engine/dm1_modern_scene.c)
        target_link_libraries(test_dm1_modern_virtual_boundary_gl PRIVATE
            firestaff_dm1_modern_gl SDL3::SDL3 m)
        add_test(NAME dm1_modern_virtual_boundary_gl
            COMMAND test_dm1_modern_virtual_boundary_gl)
        set_tests_properties(dm1_modern_virtual_boundary_gl PROPERTIES
            LABELS "dm1;modern;gpu;geometry" SKIP_RETURN_CODE 77
            ENVIRONMENT "SDL_VIDEODRIVER=offscreen")
        add_executable(test_dm1_modern_door_occlusion
            tests/test_dm1_modern_door_occlusion.c
            src/engine/dm1_modern_scene.c)
        target_include_directories(test_dm1_modern_door_occlusion PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/include)
        target_link_libraries(test_dm1_modern_door_occlusion PRIVATE
            firestaff_dm1_modern_gl SDL3::SDL3 m)
        add_test(NAME dm1_modern_door_occlusion COMMAND test_dm1_modern_door_occlusion)
        set_tests_properties(dm1_modern_door_occlusion PROPERTIES
            LABELS "dm1;modern;gpu" SKIP_RETURN_CODE 77)
        add_executable(test_dm1_modern_contact_shadows
            tests/test_dm1_modern_contact_shadows.c
            src/engine/dm1_modern_scene.c)
        target_include_directories(test_dm1_modern_contact_shadows PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/include)
        target_link_libraries(test_dm1_modern_contact_shadows PRIVATE
            firestaff_dm1_modern_gl SDL3::SDL3 m)
        add_test(NAME dm1_modern_contact_shadows COMMAND test_dm1_modern_contact_shadows)
        set_tests_properties(dm1_modern_contact_shadows PROPERTIES
            LABELS "dm1;modern;gpu" SKIP_RETURN_CODE 77)
        add_executable(test_dm1_modern_blur_fast
            tests/test_dm1_modern_blur_fast.c
            src/engine/dm1_modern_scene.c)
        target_include_directories(test_dm1_modern_blur_fast PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/include)
        target_link_libraries(test_dm1_modern_blur_fast PRIVATE m)
        add_test(NAME dm1_modern_blur_fast COMMAND test_dm1_modern_blur_fast)
        set_tests_properties(dm1_modern_blur_fast PROPERTIES LABELS "dm1;modern")
        add_executable(test_dm1_modern_hdri_gl
            tests/test_dm1_modern_hdri_gl.c
            src/engine/dm1_modern_scene.c)
        target_include_directories(test_dm1_modern_hdri_gl PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/include)
        target_link_libraries(test_dm1_modern_hdri_gl PRIVATE
            firestaff_dm1_modern_gl firestaff_dm1_modern_hdri SDL3::SDL3 m)
        add_test(NAME dm1_modern_hdri_gl COMMAND test_dm1_modern_hdri_gl
            ${CMAKE_CURRENT_SOURCE_DIR}/assets-v2/dm1/modern-hdri-preview/synthetic_atrium.pfm)
        set_tests_properties(dm1_modern_hdri_gl PROPERTIES
            LABELS "dm1;modern;gpu" SKIP_RETURN_CODE 77
            RESOURCE_LOCK "dm1_modern_gl")
        foreach(specular_case RANGE 0 7)
            add_test(NAME dm1_modern_specular_gl_${specular_case}
                COMMAND test_dm1_modern_hdri_gl
                    ${CMAKE_CURRENT_SOURCE_DIR}/assets-v2/dm1/modern-hdri-preview/synthetic_atrium.pfm
                    ${specular_case})
            set_tests_properties(dm1_modern_specular_gl_${specular_case} PROPERTIES
                LABELS "dm1;modern;gpu;specular" SKIP_RETURN_CODE 77
                RESOURCE_LOCK "dm1_modern_gl")
        endforeach()
        add_executable(test_dm1_modern_gl_adapter
            tests/test_dm1_modern_gl_adapter.c
            src/engine/dm1_modern_scene.c)
        target_include_directories(test_dm1_modern_gl_adapter PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/include)
        target_link_libraries(test_dm1_modern_gl_adapter PRIVATE
            firestaff_dm1_modern_gl SDL3::SDL3 m)
        add_test(NAME dm1_modern_gl_adapter_smoke COMMAND test_dm1_modern_gl_adapter)
        set_tests_properties(dm1_modern_gl_adapter_smoke PROPERTIES
            LABELS "dm1;modern;gpu" SKIP_RETURN_CODE 77)
    endif()
endif()
