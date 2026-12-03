set(TARGET tsnc_dump_test)

add_executable(
    ${TARGET}
    ${CMAKE_SOURCE_DIR}/tools/tsnc_dump/tsnc_dump.cpp tsnc_test_dump.cpp
)

target_compile_definitions(${TARGET} PRIVATE TSNC_DUMP_NO_ENTRY_POINT)

target_include_directories(
    ${TARGET}
    PRIVATE ${CMAKE_SOURCE_DIR}/external ${CMAKE_SOURCE_DIR}/include
            ${CMAKE_SOURCE_DIR}/tools/tsnc_tools_common
)

target_link_libraries(
    ${TARGET}
    PRIVATE gtest_main tsnc_shared tsnc_tools_common
)

tsnc_add_unit_test(${TARGET})
