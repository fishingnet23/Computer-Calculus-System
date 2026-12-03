cmake_minimum_required(VERSION 3.20)

project(ComputerAlgebraSystem VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# use local instead of fetch content
add_subdirectory(third_party/multiprecision EXCLUDE_FROM_ALL)

# Core library
file(GLOB_RECURSE SRC_FILES CONFIGURE_DEPENDS "src/*.cpp")
add_library(cas_core STATIC ${SRC_FILES})
target_include_directories(cas_core PUBLIC src)
target_link_libraries(cas_core PUBLIC Boost::multiprecision)

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    target_compile_options(cas_core PRIVATE -g)
endif()

if(EMSCRIPTEN)
    # WebAssembly target
    add_executable(cas_wasm wasm/bindings.cpp)
    target_link_libraries(cas_wasm PRIVATE cas_core)
    set_target_properties(cas_wasm PROPERTIES SUFFIX ".js")

    target_link_options(cas_wasm PRIVATE
        "-O3"
        "--bind"
        "-sWASM=1"
        "-sMODULARIZE=1"
        "-sEXPORT_ES6=1"
        "-sALLOW_MEMORY_GROWTH=1"
        "-fexceptions"
    )
    target_compile_options(cas_wasm PRIVATE "-fexceptions")

    # Automatically replace build outputs into frontend
    set(FRONTEND_DIR "${CMAKE_SOURCE_DIR}/frontend")
    add_custom_command(TARGET cas_wasm POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "${FRONTEND_DIR}"
        COMMAND ${CMAKE_COMMAND} -E copy
            "$<TARGET_FILE_DIR:cas_wasm>/cas_wasm.js"
            "$<TARGET_FILE_DIR:cas_wasm>/cas_wasm.wasm"
            "${FRONTEND_DIR}/"
        COMMENT "Copying cas_wasm.js and cas_wasm.wasm to ${FRONTEND_DIR}"
    )
else()
    # Native targets
    file(GLOB_RECURSE DEMO_FILES CONFIGURE_DEPENDS "demo/*.cpp")
    file(GLOB_RECURSE TEST_FILES CONFIGURE_DEPENDS "tests/*.cpp")

    add_executable(demo ${DEMO_FILES})
    target_link_libraries(demo PRIVATE cas_core)

    add_executable(tests ${TEST_FILES})
    target_compile_definitions(tests PRIVATE PROJECT_ROOT="${CMAKE_SOURCE_DIR}")
    target_link_libraries(tests PRIVATE cas_core)

    set_target_properties(tests PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
endif()
