# A native Linux source-build fixture, never shipped with the game. It uses
# the real patched xrGame and xrEngine implementations and a synthetic
# persistent spatial owner instead of a retail GPU/device.
if(OXRMP_PREPARED_GUEST_ACTOR AND TARGET xrGame AND CMAKE_SYSTEM_NAME STREQUAL "Linux" AND BUILD_SHARED_LIBS)
  add_executable(oxrmp_native_prepared_guest_actor EXCLUDE_FROM_ALL tests/native_prepared_guest_actor.cpp)
  target_include_directories(oxrmp_native_prepared_guest_actor PRIVATE adapters/openxray16
    "$<TARGET_PROPERTY:xrGame,INCLUDE_DIRECTORIES>" "${XRAY_SOURCE_DIR}/Externals")
  target_compile_definitions(oxrmp_native_prepared_guest_actor PRIVATE XRGAME_EXPORTS DECLARE_SPECIALIZATION PURE_DYNAMIC_CAST)
  target_link_libraries(oxrmp_native_prepared_guest_actor PRIVATE xrGame oxrmp_core "$<TARGET_PROPERTY:xrGame,LINK_LIBRARIES>")
  add_custom_target(oxrmp_check_prepared_guest_actor COMMAND $<TARGET_FILE:oxrmp_native_prepared_guest_actor>
    DEPENDS oxrmp_native_prepared_guest_actor VERBATIM)
endif()

if(OXRMP_TESTS)
  add_executable(oxrmp_prepared_guest_binding tests/prepared_guest_binding.cpp)
  target_include_directories(oxrmp_prepared_guest_binding PRIVATE adapters/openxray16)
  target_link_libraries(oxrmp_prepared_guest_binding PRIVATE oxrmp_core)
  add_test(NAME prepared_guest_scope_fence COMMAND oxrmp_prepared_guest_binding)
  if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND Python3_Interpreter_FOUND)
    add_test(NAME prepared_guest_resource_owner_order
      COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/prepared_guest_scene_owner.py")
  endif()
endif()
if(OXRMP_TESTS AND OXRMP_ENET)
  # Same real loopback/local-file fixture, with the matched native-preparation
  # capability explicitly requested but no forged registry source.
  add_executable(oxrmp_prepared_guest_ticket_fixture tests/dropin_menu_local.cpp)
  target_include_directories(oxrmp_prepared_guest_ticket_fixture PRIVATE adapters/openxray16)
  target_compile_definitions(oxrmp_prepared_guest_ticket_fixture PRIVATE OXRMP_PREPARED_GUEST_ACTOR=1)
  target_link_libraries(oxrmp_prepared_guest_ticket_fixture PRIVATE oxrmp_net)
  add_test(NAME prepared_guest_exact_ticket_negative COMMAND oxrmp_prepared_guest_ticket_fixture)
  set_tests_properties(prepared_guest_exact_ticket_negative PROPERTIES TIMEOUT 25)
endif()
