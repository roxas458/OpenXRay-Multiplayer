if(OXRMP_TESTS)
  add_executable(oxrmp_shelter_test tests/shelter_test.cpp)
  target_link_libraries(oxrmp_shelter_test PRIVATE oxrmp_core)
  add_test(NAME environment_shelter COMMAND oxrmp_shelter_test)
  add_executable(oxrmp_environment_tests tests/environment_tests.cpp)
  target_link_libraries(oxrmp_environment_tests PRIVATE oxrmp_core)
  add_test(NAME environment_tests COMMAND oxrmp_environment_tests)
  if(OXRMP_ENET AND Python3_Interpreter_FOUND)
    add_executable(oxrmp_environment_process tests/environment_process.cpp)
    target_link_libraries(oxrmp_environment_process PRIVATE oxrmp_net)
    add_test(NAME environment_process COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/campaign_process.py" "$<TARGET_FILE:oxrmp_environment_process>" environment)
    set_tests_properties(environment_process PROPERTIES TIMEOUT 30)
  endif()
endif()
if(OXRMP_TESTS AND Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/engines/openxray16/src/xrEngine/Environment.cpp")
  add_test(NAME environment_wfx_source COMMAND "${Python3_EXECUTABLE}" -B
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_wfx_edges_source.py"
    "${CMAKE_CURRENT_SOURCE_DIR}/engines/openxray16")
  add_test(NAME environment_shelter_contact_source COMMAND "${Python3_EXECUTABLE}" -B
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_shelter_contact_source.py"
    "${CMAKE_CURRENT_SOURCE_DIR}/engines/openxray16")
  add_test(NAME party_lua_api_source COMMAND "${Python3_EXECUTABLE}" -B
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_party_lua_api.py"
    "${CMAKE_CURRENT_SOURCE_DIR}/engines/openxray16")
endif()
