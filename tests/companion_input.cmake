if(OXRMP_TESTS AND OXRMP_ENET)
  add_executable(oxrmp_companion_input_state tests/companion_input_state.cpp)
  target_link_libraries(oxrmp_companion_input_state PRIVATE oxrmp_core)
  add_test(NAME companion_input_state COMMAND oxrmp_companion_input_state)
  add_executable(oxrmp_companion_input_process tests/companion_input_process.cpp)
  target_link_libraries(oxrmp_companion_input_process PRIVATE oxrmp_net)
  add_test(NAME companion_input_three_process COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/companion_input_process.py" $<TARGET_FILE:oxrmp_companion_input_process>)
  add_test(NAME companion_input_wan180 COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/companion_input_process.py" $<TARGET_FILE:oxrmp_companion_input_process> wan180)
  set_tests_properties(companion_input_three_process companion_input_wan180 PROPERTIES TIMEOUT 25)
endif()
