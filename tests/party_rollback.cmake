if(OXRMP_TESTS)
  foreach(name IN ITEMS party_rollback_file party_rollback_session save_world_witness stock_quest_witness host_save_baseline dropin_local_package dropin_local_lineage host_only_rollback host_only_recovery first_managed_enrollment manual_shared_rejoin cross_shared_rejoin cold_shared_rejoin)
    add_executable(oxrmp_${name}_test tests/${name}.cpp)
    target_include_directories(oxrmp_${name}_test PRIVATE adapters/openxray16)
    target_link_libraries(oxrmp_${name}_test PRIVATE oxrmp_core)
    add_test(NAME ${name} COMMAND oxrmp_${name}_test)
  endforeach()
  add_test(NAME host_only_recovery_auto_fixture COMMAND oxrmp_host_only_recovery_test --auto-fixture)
  set_tests_properties(host_only_recovery_auto_fixture PROPERTIES ENVIRONMENT "OXRMP_DEV_FIXTURE_HOST_AUTO_RECOVERY=1")
  add_executable(oxrmp_stock_quest_observation_test tests/stock_quest_observation.cpp)
  target_include_directories(oxrmp_stock_quest_observation_test PRIVATE adapters/openxray16)
  target_link_libraries(oxrmp_stock_quest_observation_test PRIVATE oxrmp_core Threads::Threads)
  add_test(NAME stock_quest_canonical_observation COMMAND oxrmp_stock_quest_observation_test)
  if(Python3_Interpreter_FOUND)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/engines/openxray16/src/xrGame/GamePersistent.cpp")
      add_test(NAME canonical_registry_checkpoint_source COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_canonical_registry_checkpoint.py" "${CMAKE_CURRENT_SOURCE_DIR}/engines/openxray16")
      add_test(NAME private_arrival_pin_source COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_private_arrival_pin.py" "${CMAKE_CURRENT_SOURCE_DIR}/engines/openxray16")
      add_test(NAME manual_shared_rejoin_source COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_manual_shared_rejoin.py" --engine "${CMAKE_CURRENT_SOURCE_DIR}/engines/openxray16")
    endif()
    add_test(NAME dropin_cache_retention_source COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_dropin_cache_retention.py")
    add_test(NAME cold_shared_rejoin_source COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_cold_shared_rejoin.py")
    add_test(NAME first_managed_enrollment_source COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_first_managed_enrollment.py")
    add_test(NAME passive_pm_checkpoint_source COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_passive_pm_checkpoint.py")
    add_test(NAME long_managed_rejoin_source COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_long_managed_rejoin.py")
    add_test(NAME managed_returning_source COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_managed_returning_source.py")
    add_test(NAME journal_clear_publication_fence COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/journal_clear_fence.py")
  endif()
endif()

if(TARGET xrCore AND TARGET xrCDB)
  add_executable(oxrmp_native_host_save_baseline EXCLUDE_FROM_ALL tests/native_host_save_baseline.cpp)
  target_include_directories(oxrmp_native_host_save_baseline PRIVATE adapters/openxray16 "${XRAY_SOURCE_DIR}/src" "${XRAY_SOURCE_DIR}/Externals")
  target_link_libraries(oxrmp_native_host_save_baseline PRIVATE oxrmp_core xrCore)
  add_custom_target(oxrmp_check_host_native_save COMMAND $<TARGET_FILE:oxrmp_native_host_save_baseline>
    DEPENDS oxrmp_native_host_save_baseline VERBATIM)
endif()

# Pinned Linux xrGame exports task-class symbols; the Windows DLL does not.
# The same hooks are compiled into xrGame on all platforms.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND TARGET xrGame AND TARGET xrCore AND BUILD_SHARED_LIBS)
  add_executable(oxrmp_native_host_only_recovery EXCLUDE_FROM_ALL tests/native_host_only_recovery.cpp)
  target_include_directories(oxrmp_native_host_only_recovery PRIVATE adapters/openxray16
    "$<TARGET_PROPERTY:xrGame,INCLUDE_DIRECTORIES>" "${XRAY_SOURCE_DIR}/Externals")
  target_compile_definitions(oxrmp_native_host_only_recovery PRIVATE XRGAME_EXPORTS DECLARE_SPECIALIZATION PURE_DYNAMIC_CAST)
  target_link_libraries(oxrmp_native_host_only_recovery PRIVATE xrGame oxrmp_core "$<TARGET_PROPERTY:xrGame,LINK_LIBRARIES>")
  add_custom_target(oxrmp_check_host_only_recovery COMMAND $<TARGET_FILE:oxrmp_native_host_only_recovery>
    DEPENDS oxrmp_native_host_only_recovery VERBATIM)
  add_custom_target(oxrmp_check_managed_recovery COMMAND $<TARGET_FILE:oxrmp_native_host_only_recovery> --managed-edge
    DEPENDS oxrmp_native_host_only_recovery VERBATIM)
  add_custom_target(oxrmp_check_host_only_auto_recovery COMMAND ${CMAKE_COMMAND} -E env OXRMP_DEV_FIXTURE_HOST_AUTO_RECOVERY=1
    $<TARGET_FILE:oxrmp_native_host_only_recovery> --auto-fixture DEPENDS oxrmp_native_host_only_recovery VERBATIM)
  add_executable(oxrmp_native_stock_journal_witness EXCLUDE_FROM_ALL tests/native_stock_journal_witness.cpp)
  target_include_directories(oxrmp_native_stock_journal_witness PRIVATE adapters/openxray16
    "$<TARGET_PROPERTY:xrGame,INCLUDE_DIRECTORIES>" "${XRAY_SOURCE_DIR}/Externals")
  target_compile_definitions(oxrmp_native_stock_journal_witness PRIVATE XRGAME_EXPORTS DECLARE_SPECIALIZATION PURE_DYNAMIC_CAST)
  target_link_libraries(oxrmp_native_stock_journal_witness PRIVATE xrGame oxrmp_core "$<TARGET_PROPERTY:xrGame,LINK_LIBRARIES>")
  add_custom_target(oxrmp_check_stock_journal_witness COMMAND $<TARGET_FILE:oxrmp_native_stock_journal_witness>
    DEPENDS oxrmp_native_stock_journal_witness VERBATIM)
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND TARGET xrGame AND TARGET xrCore AND BUILD_SHARED_LIBS)
  add_executable(oxrmp_native_stock_quest_witness EXCLUDE_FROM_ALL tests/native_stock_quest_witness.cpp)
  target_include_directories(oxrmp_native_stock_quest_witness PRIVATE adapters/openxray16
    "$<TARGET_PROPERTY:xrGame,INCLUDE_DIRECTORIES>" "${XRAY_SOURCE_DIR}/Externals")
  target_compile_definitions(oxrmp_native_stock_quest_witness PRIVATE XRGAME_EXPORTS DECLARE_SPECIALIZATION PURE_DYNAMIC_CAST)
  target_link_libraries(oxrmp_native_stock_quest_witness PRIVATE xrGame oxrmp_core "$<TARGET_PROPERTY:xrGame,LINK_LIBRARIES>")
  if(TARGET oxrmp_net)
    target_compile_definitions(oxrmp_native_stock_quest_witness PRIVATE OXRMP_NATIVE_TEST_OBSERVER_JOURNAL)
    target_link_libraries(oxrmp_native_stock_quest_witness PRIVATE oxrmp_net)
  endif()
  add_custom_target(oxrmp_check_stock_quest_witness COMMAND $<TARGET_FILE:oxrmp_native_stock_quest_witness>
    DEPENDS oxrmp_native_stock_quest_witness VERBATIM)
endif()
