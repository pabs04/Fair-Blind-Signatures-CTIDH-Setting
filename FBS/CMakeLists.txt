set(FBS_USER_SOURCES
    fbs_user_main.c
    user_simulation.c
    challenge_hash.c
    multikeygen.c
    perm.c
    public_key_seed.c
    fbs_counters.c
)

set(SECSIDH_FBS_BENCHMARK_RUNS "1" CACHE STRING "Number of FBS user benchmark runs")
if(NOT SECSIDH_FBS_BENCHMARK_RUNS OR SECSIDH_FBS_BENCHMARK_RUNS STREQUAL "OFF")
    set(SECSIDH_FBS_BENCHMARK_RUNS "1" CACHE STRING "Number of FBS user benchmark runs" FORCE)
    message(STATUS "Setting SECSIDH_FBS_BENCHMARK_RUNS to default value: 1")
endif()

find_package(OpenMP)

macro(SECSIDH_FBS_USER_EXE bits)
    if(SECSIDH_ENABLE_CTIDH${bits})
        add_executable(fbs-user-${bits}.main ${FBS_USER_SOURCES})
        if(CMAKE_C_COMPILER_ID MATCHES "Clang")
            target_compile_options(fbs-user-${bits}.main PUBLIC -Wno-language-extension-token)
        endif()
        set_target_properties(fbs-user-${bits}.main PROPERTIES C_EXTENSIONS ON)
        target_include_directories(
            fbs-user-${bits}.main
            PUBLIC
            ${CMAKE_SOURCE_DIR}/src/CTIDH/.
            ${CMAKE_SOURCE_DIR}/src/common
            ${CMAKE_SOURCE_DIR}/src/common/fp
            ${CMAKE_SOURCE_DIR}/FBS
        )
        target_link_libraries(fbs-user-${bits}.main PUBLIC secsidh)
        if(OpenMP_C_FOUND)
            target_link_libraries(fbs-user-${bits}.main PUBLIC OpenMP::OpenMP_C)
        endif()
        target_compile_definitions(fbs-user-${bits}.main PRIVATE BITS=${bits} NAMESPACE_NAME=${bits})
        target_compile_definitions(fbs-user-${bits}.main PRIVATE "P${bits}" "CTIDH")
        if(SECSIDH_USE_KARATSUBA)
            target_compile_definitions(fbs-user-${bits}.main PRIVATE "KARATSUBA")
        endif()
        if(SECSIDH_USE_GMP)
            target_compile_definitions(fbs-user-${bits}.main PRIVATE "GMP")
        endif()

        add_custom_target(benchmark-fbs-user-${bits}
            COMMAND ${CMAKE_COMMAND} -E echo "Running FBS user benchmark for CTIDH-${bits} with ${SECSIDH_FBS_BENCHMARK_RUNS} iterations..."
            COMMAND /bin/sh -c "$<TARGET_FILE:fbs-user-${bits}.main> -bench-fbs ${SECSIDH_FBS_BENCHMARK_RUNS} > ${CMAKE_BINARY_DIR}/benchmark-fbs-user-${bits}.csv"
            COMMAND ${CMAKE_COMMAND} -E echo "Saved ${CMAKE_BINARY_DIR}/benchmark-fbs-user-${bits}.csv"
            DEPENDS fbs-user-${bits}.main
            COMMENT "Benchmarking the full FBS user flow for CTIDH-${bits}"
            VERBATIM
        )

        add_custom_target(benchmark-fbs-user-table-${bits}
            COMMAND ${CMAKE_COMMAND} -E echo "Running full FBS user table for CTIDH-${bits} with ${SECSIDH_FBS_BENCHMARK_RUNS} iterations..."
            COMMAND /bin/sh -c "$<TARGET_FILE:fbs-user-${bits}.main> -bench-fbs ${SECSIDH_FBS_BENCHMARK_RUNS} > ${CMAKE_BINARY_DIR}/benchmark-fbs-user-table-${bits}.csv"
            COMMAND ${CMAKE_COMMAND} -E echo "Saved ${CMAKE_BINARY_DIR}/benchmark-fbs-user-table-${bits}.csv"
            DEPENDS fbs-user-${bits}.main
            COMMENT "Benchmarking the full FBS user table for CTIDH-${bits}"
            VERBATIM
        )
    endif()
endmacro()

foreach(bits IN ITEMS ${SECSIDH_PARAMETER_SETS_CTIDH})
    SECSIDH_FBS_USER_EXE(${bits})
endforeach()

add_custom_target(benchmark-fbs-user
    COMMENT "Running all FBS user benchmarks"
)

add_custom_target(benchmark-fbs-user-table
    COMMENT "Running all full FBS user table benchmarks"
)

foreach(bits IN ITEMS ${SECSIDH_PARAMETER_SETS_CTIDH})
    if(SECSIDH_ENABLE_CTIDH${bits})
        add_dependencies(benchmark-fbs-user benchmark-fbs-user-${bits})
        add_dependencies(benchmark-fbs-user-table benchmark-fbs-user-table-${bits})
    endif()
endforeach()
