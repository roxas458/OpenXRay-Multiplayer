# Private stock engine symbols/fixture source: Linux native integration check.
# Not shipped in the game and not linked from the production adapter.
if(TARGET xrGame AND CMAKE_SYSTEM_NAME STREQUAL "Linux" AND BUILD_SHARED_LIBS)
  add_executable(oxrmp_native_registry_origin EXCLUDE_FROM_ALL tests/native_registry_origin.cpp)
  target_include_directories(oxrmp_native_registry_origin PRIVATE adapters/openxray16
    "$<TARGET_PROPERTY:xrGame,INCLUDE_DIRECTORIES>" "${XRAY_SOURCE_DIR}/Externals")
  target_compile_definitions(oxrmp_native_registry_origin PRIVATE XRGAME_EXPORTS DECLARE_SPECIALIZATION PURE_DYNAMIC_CAST)
  target_link_libraries(oxrmp_native_registry_origin PRIVATE xrGame oxrmp_core "$<TARGET_PROPERTY:xrGame,LINK_LIBRARIES>")
  add_custom_target(oxrmp_check_registry_origin COMMAND $<TARGET_FILE:oxrmp_native_registry_origin>
    DEPENDS oxrmp_native_registry_origin VERBATIM)
endif()
if(TARGET xrGame AND CMAKE_SYSTEM_NAME STREQUAL "Linux" AND BUILD_SHARED_LIBS)
  add_executable(oxrmp_native_entity_probe EXCLUDE_FROM_ALL tests/native_entity_probe.cpp)
  target_include_directories(oxrmp_native_entity_probe PRIVATE adapters/openxray16
    "$<TARGET_PROPERTY:xrGame,INCLUDE_DIRECTORIES>" "${XRAY_SOURCE_DIR}/Externals")
  target_compile_definitions(oxrmp_native_entity_probe PRIVATE XRGAME_EXPORTS DECLARE_SPECIALIZATION PURE_DYNAMIC_CAST)
  target_link_libraries(oxrmp_native_entity_probe PRIVATE xrGame oxrmp_net "$<TARGET_PROPERTY:xrGame,LINK_LIBRARIES>")
  add_custom_target(oxrmp_check_native_entity_probe COMMAND $<TARGET_FILE:oxrmp_native_entity_probe>
    DEPENDS oxrmp_native_entity_probe VERBATIM)
endif()
if(OXRMP_TESTS)
  add_executable(oxrmp_host_snapshot_route tests/host_snapshot_route.cpp)
  target_include_directories(oxrmp_host_snapshot_route PRIVATE adapters/openxray16)
  target_link_libraries(oxrmp_host_snapshot_route PRIVATE oxrmp_core)
  add_test(NAME host_snapshot_recipient_contract COMMAND oxrmp_host_snapshot_route)
endif()
if(TARGET xrGame AND CMAKE_SYSTEM_NAME STREQUAL "Linux" AND BUILD_SHARED_LIBS)
  add_executable(oxrmp_native_remote_scene EXCLUDE_FROM_ALL tests/native_remote_scene_lifetime.cpp)
  target_include_directories(oxrmp_native_remote_scene PRIVATE adapters/openxray16
    "$<TARGET_PROPERTY:xrGame,INCLUDE_DIRECTORIES>" "${XRAY_SOURCE_DIR}/Externals")
  target_compile_definitions(oxrmp_native_remote_scene PRIVATE XRGAME_EXPORTS DECLARE_SPECIALIZATION PURE_DYNAMIC_CAST)
  target_link_libraries(oxrmp_native_remote_scene PRIVATE xrGame oxrmp_core "$<TARGET_PROPERTY:xrGame,LINK_LIBRARIES>")
  add_custom_target(oxrmp_check_remote_scene COMMAND $<TARGET_FILE:oxrmp_native_remote_scene>
    DEPENDS oxrmp_native_remote_scene VERBATIM)
endif()
if(OXRMP_TESTS AND OXRMP_ENET)
  add_executable(oxrmp_remote_scene_lifetime tests/remote_scene_lifetime.cpp)
  target_include_directories(oxrmp_remote_scene_lifetime PRIVATE adapters/openxray16)
  target_link_libraries(oxrmp_remote_scene_lifetime PRIVATE oxrmp_net)
  add_test(NAME remote_scene_connection_lifetime COMMAND oxrmp_remote_scene_lifetime)
endif()
