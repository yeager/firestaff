# Native replay build provenance. The generated object is linked into the
# CMake-owned replay target after its native library has been built.
function(theron_bind_replay_provenance target)
    # Bind the replay executable to the source inputs of its native library.
    # Generate after the library, and regenerate on source additions/changes.
    file(GLOB_RECURSE THERON_REPLAY_PROVENANCE_INPUTS CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/src/theron/*.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/theron/*.h")
    file(GLOB THERON_REPLAY_PROVENANCE_HEADERS CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/include/theron*.h")
    # A changed list must invalidate the receipt even when an input was
    # removed. A shorter DEPENDS list alone does not make an output stale.
    string(JOIN "\n" THERON_REPLAY_INPUT_LIST
        ${THERON_REPLAY_PROVENANCE_INPUTS} ${THERON_REPLAY_PROVENANCE_HEADERS})
    set(THERON_REPLAY_INPUT_MANIFEST
        "${CMAKE_CURRENT_BINARY_DIR}/generated/theron_native_provenance_inputs.txt")
    file(GENERATE OUTPUT "${THERON_REPLAY_INPUT_MANIFEST}"
        CONTENT "${THERON_REPLAY_INPUT_LIST}\n")
    set(THERON_REPLAY_PROVENANCE_C
        "${CMAKE_CURRENT_BINARY_DIR}/generated/theron_native_provenance.c")
    add_custom_command(OUTPUT "${THERON_REPLAY_PROVENANCE_C}"
        COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/scripts/theron_native_provenance.py"
            --source-root "${CMAKE_CURRENT_SOURCE_DIR}"
            --emit-c "${THERON_REPLAY_PROVENANCE_C}"
        DEPENDS firestaff_theron firestaff_zip_extract "${THERON_REPLAY_INPUT_MANIFEST}"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/shared/firestaff_zip_extract.c"
            "${CMAKE_CURRENT_SOURCE_DIR}/include/asset_find_by_hash.h"
            "${CMAKE_CURRENT_SOURCE_DIR}/include/asset_status_m12.h"
            "${CMAKE_CURRENT_SOURCE_DIR}/include/config_m12.h"
            "${CMAKE_CURRENT_SOURCE_DIR}/include/firestaff_cp932.h"
            "${CMAKE_CURRENT_SOURCE_DIR}/include/firestaff_theron_media_classify.h"
            "${CMAKE_CURRENT_SOURCE_DIR}/include/firestaff_zip_extract.h"
            "${CMAKE_CURRENT_SOURCE_DIR}/include/fs_portable_compat.h"
            "${CMAKE_CURRENT_SOURCE_DIR}/include/menu_input_m12.h"
            "${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt"
            "${CMAKE_CURRENT_SOURCE_DIR}/cmake/TheronNativeProvenance.cmake"
            "${CMAKE_CURRENT_SOURCE_DIR}/scripts/theron_native_provenance.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_theron_v1_native_frontend.c"
            ${THERON_REPLAY_PROVENANCE_INPUTS} ${THERON_REPLAY_PROVENANCE_HEADERS}
        VERBATIM)
    target_sources(${target} PRIVATE "${THERON_REPLAY_PROVENANCE_C}")
endfunction()
