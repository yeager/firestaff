# Optional geometric DM1 GPU prototype. This is separate from firestaff_m11
# and never changes the authenticated classic presentation path.
target_sources(firestaff_m11 PRIVATE
    src/engine/dm1_modern_backend_registry.c)

if(BUILD_TESTING)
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

find_package(OpenGL QUIET)
if(TARGET SDL3::SDL3 AND OpenGL_FOUND)
    add_library(firestaff_dm1_modern_gl STATIC
        src/engine/dm1_modern_gl.c
        src/engine/dm1_modern_gl_adapter.c)
    target_include_directories(firestaff_dm1_modern_gl PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(firestaff_dm1_modern_gl PUBLIC SDL3::SDL3)
    target_link_libraries(firestaff PRIVATE firestaff_dm1_modern_gl)
    target_compile_definitions(firestaff PRIVATE FIRESTAFF_DM1_MODERN_GL_AVAILABLE=1)

    if(BUILD_TESTING)
        add_executable(test_dm1_modern_gl
            tests/test_dm1_modern_gl.c
            src/engine/dm1_modern_scene.c)
        target_include_directories(test_dm1_modern_gl PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/include)
        target_link_libraries(test_dm1_modern_gl PRIVATE
            firestaff_dm1_modern_gl SDL3::SDL3)
        if(NOT MSVC)
            target_link_libraries(test_dm1_modern_gl PRIVATE m)
        endif()
        add_test(NAME dm1_modern_gl_smoke COMMAND test_dm1_modern_gl)
        set_tests_properties(dm1_modern_gl_smoke PROPERTIES
            LABELS "dm1;modern;gpu" SKIP_RETURN_CODE 77)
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
