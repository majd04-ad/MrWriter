find_package(Qt6 REQUIRED COMPONENTS Test)

add_executable(tst_fileformat tst_fileformat.cpp)
target_link_libraries(tst_fileformat PRIVATE MrWriterCore Qt6::Test)
target_compile_definitions(tst_fileformat PRIVATE MRWRITER_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")
mrwriter_target_defaults(tst_fileformat)

add_test(NAME tst_fileformat COMMAND tst_fileformat)
set_tests_properties(tst_fileformat PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
