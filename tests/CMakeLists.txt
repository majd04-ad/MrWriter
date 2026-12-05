find_package(Qt6 REQUIRED COMPONENTS Test)

# Adds a Qt Test executable tests/<name>.cpp linked against the given libraries,
# run by ctest on the offscreen platform so that no display is needed.
function(mrwriter_add_test name)
  add_executable(${name} ${name}.cpp)
  target_link_libraries(${name} PRIVATE ${ARGN} Qt6::Test)
  target_compile_definitions(${name} PRIVATE MRWRITER_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")
  mrwriter_target_defaults(${name})
  add_test(NAME ${name} COMMAND ${name})
  set_tests_properties(${name} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endfunction()

mrwriter_add_test(tst_fileformat MrWriterCore)
mrwriter_add_test(tst_model MrWriterCore)
mrwriter_add_test(tst_commands MrWriterApp)
mrwriter_add_test(tst_settings MrWriterApp)
target_sources(tst_commands PRIVATE cursors.qrc)
