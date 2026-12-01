cmake_minimum_required(VERSION 3.16)
project(dasWebGPU CXX)

# Two builds of one source list:
#   emscripten -> _wasm[_st]/liblibDasModuleWebGPU.a, the module a cross-compiled program links
#   desktop    -> dasModuleWebGPU.shared_module, loaded by the cross-compiling host for the
#                 module's signatures; its wgpu* are link-only stubs and never run

if(NOT DEFINED DASLANG_DIR)
    message(FATAL_ERROR "DASLANG_DIR must be set to the daslang SDK root")
endif()

set(DAS_WEBGPU_DIR ${CMAKE_CURRENT_LIST_DIR})
set(DAS_WEBGPU_SRC
    ${DAS_WEBGPU_DIR}/src/dasWebGPU.h
    ${DAS_WEBGPU_DIR}/src/dasWebGPU.cpp
    ${DAS_WEBGPU_DIR}/src/dasWebGPU.gen.h
    ${DAS_WEBGPU_DIR}/src/dasWebGPU.gen_enums.cpp
    ${DAS_WEBGPU_DIR}/src/dasWebGPU.gen_structs.cpp
    ${DAS_WEBGPU_DIR}/src/dasWebGPU.gen_funcs.cpp
    ${DAS_WEBGPU_DIR}/src/dasWebGPU.gen_stubs.cpp
    ${DAS_WEBGPU_DIR}/src/dasWebGPU.gen_check.cpp
)

if(EMSCRIPTEN)
    # The flags below have to match the daslang runtime archive the program links: memory64
    # always, threads only when that runtime is threaded (`daspkg build --wasm` builds it threaded).
    option(DAS_WEBGPU_WASM_PTHREADS "Build for a threaded daslang wasm runtime (-pthread)" ON)
    if(DAS_WEBGPU_WASM_PTHREADS)
        set(DAS_WEBGPU_WASM_OUTDIR "${DAS_WEBGPU_DIR}/_wasm")
    else()
        set(DAS_WEBGPU_WASM_OUTDIR "${DAS_WEBGPU_DIR}/_wasm_st")
    endif()
    message(STATUS "dasWebGPU: emscripten build (pthreads=${DAS_WEBGPU_WASM_PTHREADS}) -> ${DAS_WEBGPU_WASM_OUTDIR}")

    add_library(dasModuleWebGPU STATIC ${DAS_WEBGPU_SRC})
    target_compile_features(dasModuleWebGPU PRIVATE cxx_std_17)
    # webgpu.h comes from emscripten's port here, not from web_include: dasWebGPU.gen_check.cpp
    # compares the two
    target_compile_options(dasModuleWebGPU PRIVATE
        --use-port=emdawnwebgpu
        -fno-rtti -msimd128 -mnontrapping-fptoint
        -fwasm-exceptions -sWASM_LEGACY_EXCEPTIONS=0
        -sMEMORY64=1)
    if(DAS_WEBGPU_WASM_PTHREADS)
        target_compile_options(dasModuleWebGPU PRIVATE -pthread)
    endif()
    target_compile_definitions(dasModuleWebGPU PRIVATE DAS_NO_ASSERTIONS DAS_ENABLE_EXCEPTIONS _EMSCRIPTEN_VER)
    target_include_directories(dasModuleWebGPU PRIVATE ${DASLANG_DIR}/include ${DAS_WEBGPU_DIR}/src)
    set_target_properties(dasModuleWebGPU PROPERTIES
        PREFIX "" OUTPUT_NAME "liblibDasModuleWebGPU" SUFFIX ".a"
        ARCHIVE_OUTPUT_DIRECTORY "${DAS_WEBGPU_WASM_OUTDIR}")
else()
    add_library(dasModuleWebGPU SHARED ${DAS_WEBGPU_SRC})
    target_compile_features(dasModuleWebGPU PRIVATE cxx_std_17)
    target_compile_definitions(dasModuleWebGPU PRIVATE
        DAS_MOD_EXPORTS DAS_ENABLE_DLL=1
        $<$<CONFIG:Release>:DAS_NO_ASSERTIONS>
        $<$<CONFIG:MinSizeRel>:DAS_NO_ASSERTIONS>
        $<$<CONFIG:RelWithDebInfo>:DAS_NO_ASSERTIONS>)
    target_include_directories(dasModuleWebGPU PRIVATE
        ${DASLANG_DIR}/include ${DAS_WEBGPU_DIR}/src ${DAS_WEBGPU_DIR}/web_include)
    if(WIN32)
        if(EXISTS "${DASLANG_DIR}/lib/Release/libDaScriptDyn.lib")
            target_link_libraries(dasModuleWebGPU PRIVATE
                ${DASLANG_DIR}/lib/Release/libDaScriptDyn.lib
                ${DASLANG_DIR}/lib/Release/libDaScriptDyn_runtime.lib)
        else()
            target_link_libraries(dasModuleWebGPU PRIVATE
                ${DASLANG_DIR}/lib/libDaScriptDyn.lib
                ${DASLANG_DIR}/lib/libDaScriptDyn_runtime.lib)
        endif()
    elseif(APPLE)
        target_link_libraries(dasModuleWebGPU PRIVATE
            ${DASLANG_DIR}/lib/liblibDaScriptDyn.dylib
            ${DASLANG_DIR}/lib/liblibDaScriptDyn_runtime.dylib)
    else()
        target_link_libraries(dasModuleWebGPU PRIVATE
            ${DASLANG_DIR}/lib/liblibDaScriptDyn.so
            ${DASLANG_DIR}/lib/liblibDaScriptDyn_runtime.so)
    endif()
    if(MSVC)
        target_compile_options(dasModuleWebGPU PRIVATE /wd4005 /bigobj
            $<$<CONFIG:Release>:/GR->
            $<$<CONFIG:MinSizeRel>:/GR->
            $<$<CONFIG:RelWithDebInfo>:/GR->)
    else()
        target_compile_options(dasModuleWebGPU PRIVATE
            $<$<CONFIG:Release>:-fno-rtti>
            $<$<CONFIG:MinSizeRel>:-fno-rtti>
            $<$<CONFIG:RelWithDebInfo>:-fno-rtti>)
    endif()
    set_target_properties(dasModuleWebGPU PROPERTIES
        SUFFIX ".shared_module"
        PREFIX ""
        RUNTIME_OUTPUT_DIRECTORY "${DAS_WEBGPU_DIR}"
        RUNTIME_OUTPUT_DIRECTORY_RELEASE "${DAS_WEBGPU_DIR}"
        LIBRARY_OUTPUT_DIRECTORY "${DAS_WEBGPU_DIR}"
        LIBRARY_OUTPUT_DIRECTORY_RELEASE "${DAS_WEBGPU_DIR}"
        ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
        ARCHIVE_OUTPUT_DIRECTORY_RELEASE "${CMAKE_CURRENT_BINARY_DIR}")
endif()
