# Every native fixture must see the same adapter-owned Prepared class layout
# as the actual xrGame built with this explicit optional role.
if(OXRMP_PREPARED_GUEST_BODY)
  add_compile_definitions(OXRMP_PREPARED_GUEST_BODY=1)
endif()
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
  add_executable(oxrmp_prepared_guest_body_config tests/prepared_guest_body_config.cpp)
  target_include_directories(oxrmp_prepared_guest_body_config PRIVATE adapters/openxray16)
  target_compile_features(oxrmp_prepared_guest_body_config PRIVATE cxx_std_17)
  add_test(NAME prepared_guest_body_config COMMAND oxrmp_prepared_guest_body_config)
endif()
if(OXRMP_TESTS AND Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/engines/openxray16/src/xrGame/Actor.cpp")
  add_test(NAME prepared_guest_body_config_source
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_prepared_guest_body_config_source.py"
      --engine "${CMAKE_CURRENT_SOURCE_DIR}/engines/openxray16")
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
  target_compile_definitions(oxrmp_prepared_guest_ticket_fixture PRIVATE OXRMP_PREPARED_GUEST_ACTOR=1 OXRMP_PREPARED_GUEST_GAME_CONTEXT=1)
  target_link_libraries(oxrmp_prepared_guest_ticket_fixture PRIVATE oxrmp_net)
  add_test(NAME prepared_guest_exact_ticket_negative COMMAND oxrmp_prepared_guest_ticket_fixture)
  set_tests_properties(prepared_guest_exact_ticket_negative PROPERTIES TIMEOUT 25)
endif()

# Pinned stock-source audit. It runs only with the actual engine checkout;
# no native build, renderer or unsafe partially initialized actor call.
if(OXRMP_TESTS AND Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/engines/openxray16/src/xrGame/Actor.cpp")
  add_test(NAME native_actor_visual_admission_audit
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/native_actor_visual_admission_audit.py"
      --engine "${CMAKE_CURRENT_SOURCE_DIR}/engines/openxray16")
endif()

# Explicit additional matched-engine stock client Game context fixture. Do
# not run this executable against the standard one-DLL overlay or retail game.
if(OXRMP_PREPARED_GUEST_ACTOR AND OXRMP_PREPARED_GUEST_GAME_CONTEXT AND TARGET xrGame AND CMAKE_SYSTEM_NAME STREQUAL "Linux" AND BUILD_SHARED_LIBS)
  add_executable(oxrmp_native_prepared_guest_game EXCLUDE_FROM_ALL tests/native_prepared_guest_game.cpp)
  target_include_directories(oxrmp_native_prepared_guest_game PRIVATE adapters/openxray16
    "$<TARGET_PROPERTY:xrGame,INCLUDE_DIRECTORIES>" "${XRAY_SOURCE_DIR}/Externals")
  target_compile_definitions(oxrmp_native_prepared_guest_game PRIVATE XRGAME_EXPORTS DECLARE_SPECIALIZATION PURE_DYNAMIC_CAST OXRMP_PREPARED_GUEST_GAME_CONTEXT=1)
  target_link_libraries(oxrmp_native_prepared_guest_game PRIVATE xrGame oxrmp_core "$<TARGET_PROPERTY:xrGame,LINK_LIBRARIES>")
  add_custom_target(oxrmp_check_prepared_guest_game COMMAND $<TARGET_FILE:oxrmp_native_prepared_guest_game>
    DEPENDS oxrmp_native_prepared_guest_game VERBATIM)
endif()
if(OXRMP_TESTS)
  add_executable(oxrmp_prepared_guest_game_seed tests/prepared_guest_game_seed.cpp)
  target_include_directories(oxrmp_prepared_guest_game_seed PRIVATE adapters/openxray16 core/include)
  add_test(NAME prepared_guest_game_seed COMMAND oxrmp_prepared_guest_game_seed)
endif()

# Matched full-kit only: explicit inert task-manager resource, no live Level.
if(OXRMP_PREPARED_GUEST_ACTOR AND OXRMP_PREPARED_GUEST_GAME_CONTEXT AND TARGET xrGame AND CMAKE_SYSTEM_NAME STREQUAL "Linux" AND BUILD_SHARED_LIBS)
  add_executable(oxrmp_native_prepared_guest_task_manager EXCLUDE_FROM_ALL tests/native_prepared_guest_task_manager.cpp)
  target_include_directories(oxrmp_native_prepared_guest_task_manager PRIVATE adapters/openxray16
    "$<TARGET_PROPERTY:xrGame,INCLUDE_DIRECTORIES>" "${XRAY_SOURCE_DIR}/Externals")
  target_compile_definitions(oxrmp_native_prepared_guest_task_manager PRIVATE XRGAME_EXPORTS DECLARE_SPECIALIZATION PURE_DYNAMIC_CAST OXRMP_PREPARED_GUEST_GAME_CONTEXT=1)
  target_link_libraries(oxrmp_native_prepared_guest_task_manager PRIVATE xrGame oxrmp_core "$<TARGET_PROPERTY:xrGame,LINK_LIBRARIES>")
  add_custom_target(oxrmp_check_prepared_guest_task_manager COMMAND $<TARGET_FILE:oxrmp_native_prepared_guest_task_manager>
    DEPENDS oxrmp_native_prepared_guest_task_manager VERBATIM)
endif()
if(OXRMP_TESTS)
  add_executable(oxrmp_prepared_guest_task_role tests/prepared_guest_task_role.cpp)
  target_include_directories(oxrmp_prepared_guest_task_role PRIVATE adapters/openxray16 core/include)
  target_compile_features(oxrmp_prepared_guest_task_role PRIVATE cxx_std_17)
  target_link_libraries(oxrmp_prepared_guest_task_role PRIVATE Threads::Threads)
  add_test(NAME prepared_guest_task_role COMMAND oxrmp_prepared_guest_task_role)
endif()

if(OXRMP_TESTS AND Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/engines/openxray16/src/xrGame/GametaskManager.cpp")
  add_test(NAME prepared_guest_task_overlay_source
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_prepared_guest_task_overlay.py"
      --engine "${CMAKE_CURRENT_SOURCE_DIR}/engines/openxray16" --mode pinned)
endif()

if(OXRMP_PREPARED_GUEST_ACTOR AND OXRMP_PREPARED_GUEST_GAME_CONTEXT AND OXRMP_PREPARED_GUEST_PHYSICS AND TARGET xrGame AND CMAKE_SYSTEM_NAME STREQUAL "Linux" AND BUILD_SHARED_LIBS)
  add_executable(oxrmp_native_prepared_guest_physics EXCLUDE_FROM_ALL tests/native_prepared_guest_physics.cpp)
  target_include_directories(oxrmp_native_prepared_guest_physics PRIVATE adapters/openxray16
    "$<TARGET_PROPERTY:xrGame,INCLUDE_DIRECTORIES>" "${XRAY_SOURCE_DIR}/Externals")
  target_compile_definitions(oxrmp_native_prepared_guest_physics PRIVATE XRGAME_EXPORTS DECLARE_SPECIALIZATION PURE_DYNAMIC_CAST OXRMP_PREPARED_GUEST_PHYSICS=1)
  target_link_libraries(oxrmp_native_prepared_guest_physics PRIVATE xrGame oxrmp_core "$<TARGET_PROPERTY:xrGame,LINK_LIBRARIES>")
  add_custom_target(oxrmp_check_prepared_guest_physics COMMAND $<TARGET_FILE:oxrmp_native_prepared_guest_physics>
    DEPENDS oxrmp_native_prepared_guest_physics VERBATIM)
endif()

if(OXRMP_TESTS)
  add_executable(oxrmp_prepared_guest_game_binding tests/prepared_guest_game_binding.cpp)
  target_include_directories(oxrmp_prepared_guest_game_binding PRIVATE adapters/openxray16 core/include)
  add_test(NAME prepared_guest_game_binding COMMAND oxrmp_prepared_guest_game_binding)
endif()

if(OXRMP_TESTS AND CMAKE_SYSTEM_NAME STREQUAL "Linux" AND Python3_Interpreter_FOUND)
  add_test(NAME prepared_guest_game_owner_order COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/prepared_guest_game_owner.py")
endif()

# Optional Prepared guest HUD policy only, never installs game UI.
if(OXRMP_TESTS)
  add_executable(oxrmp_prepared_guest_hud_policy tests/prepared_guest_hud_policy.cpp)
  target_include_directories(oxrmp_prepared_guest_hud_policy PRIVATE adapters/openxray16)
  target_compile_features(oxrmp_prepared_guest_hud_policy PRIVATE cxx_std_17)
  add_test(NAME prepared_guest_hud_policy COMMAND oxrmp_prepared_guest_hud_policy)
endif()
if(OXRMP_TESTS AND Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/engines/openxray16/src/xrGame/HUDManager.cpp")
  add_test(NAME prepared_guest_hud_overlay_source
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_prepared_guest_hud_overlay.py"
      --engine "${CMAKE_CURRENT_SOURCE_DIR}/engines/openxray16" --mode pinned)
endif()

if(OXRMP_TESTS)
  add_executable(oxrmp_prepared_guest_world_order tests/prepared_guest_world_order.cpp)
  target_include_directories(oxrmp_prepared_guest_world_order PRIVATE adapters/openxray16)
  add_test(NAME prepared_guest_world_order COMMAND oxrmp_prepared_guest_world_order)
endif()
if(OXRMP_PREPARED_GUEST_WORLD AND OXRMP_PREPARED_GUEST_PHYSICS AND TARGET xrGame AND CMAKE_SYSTEM_NAME STREQUAL "Linux" AND BUILD_SHARED_LIBS)
  add_executable(oxrmp_native_prepared_guest_world EXCLUDE_FROM_ALL tests/native_prepared_guest_world.cpp)
  target_include_directories(oxrmp_native_prepared_guest_world PRIVATE adapters/openxray16
    "$<TARGET_PROPERTY:xrGame,INCLUDE_DIRECTORIES>" "${XRAY_SOURCE_DIR}/Externals")
  target_compile_definitions(oxrmp_native_prepared_guest_world PRIVATE XRGAME_EXPORTS DECLARE_SPECIALIZATION PURE_DYNAMIC_CAST OXRMP_PREPARED_GUEST_WORLD=1)
  target_link_libraries(oxrmp_native_prepared_guest_world PRIVATE xrGame oxrmp_core "$<TARGET_PROPERTY:xrGame,LINK_LIBRARIES>")
  add_custom_target(oxrmp_check_prepared_guest_world COMMAND $<TARGET_FILE:oxrmp_native_prepared_guest_world>
    DEPENDS oxrmp_native_prepared_guest_world VERBATIM)
endif()


if(OXRMP_TESTS AND Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/engines/openxray16/src/xrPhysics/PHActorCharacter.cpp")
  if(OXRMP_PREPARED_GUEST_BODY)
    set(_oxrmp_body_overlay_mode fixture)
  else()
    set(_oxrmp_body_overlay_mode default)
  endif()
  add_test(NAME prepared_guest_body_overlay_source
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_prepared_guest_body_overlay.py"
      --engine "${CMAKE_CURRENT_SOURCE_DIR}/engines/openxray16" --mode "${_oxrmp_body_overlay_mode}")
endif()

# Future admitted story exclusion contract, no actual runtime role installation.
if(OXRMP_TESTS)
  add_executable(oxrmp_guest_story_scope tests/guest_story_scope.cpp)
  target_include_directories(oxrmp_guest_story_scope PRIVATE adapters/openxray16 core/include)
  target_compile_features(oxrmp_guest_story_scope PRIVATE cxx_std_17)
  target_link_libraries(oxrmp_guest_story_scope PRIVATE Threads::Threads)
  add_test(NAME guest_story_scope_contract COMMAND oxrmp_guest_story_scope)
  add_executable(oxrmp_managed_guest_story_scope tests/managed_guest_story_scope.cpp)
  target_include_directories(oxrmp_managed_guest_story_scope PRIVATE adapters/openxray16 core/include)
  target_compile_features(oxrmp_managed_guest_story_scope PRIVATE cxx_std_17)
  target_link_libraries(oxrmp_managed_guest_story_scope PRIVATE Threads::Threads)
  add_test(NAME managed_guest_story_scope_contract COMMAND oxrmp_managed_guest_story_scope)
endif()
if(OXRMP_TESTS AND Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/engines/openxray16/src/xrGame/actor_communication.cpp")
  add_test(NAME guest_story_overlay_source COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_guest_story_role.py"
    --engine "${CMAKE_CURRENT_SOURCE_DIR}/engines/openxray16")
endif()
if(OXRMP_PREPARED_GUEST_GAME_CONTEXT AND TARGET xrLuabind AND TARGET xrLuaJIT AND TARGET xrGame AND CMAKE_SYSTEM_NAME STREQUAL "Linux" AND BUILD_SHARED_LIBS)
  add_executable(oxrmp_native_guest_story_adopt EXCLUDE_FROM_ALL tests/guest_story_adopt.cpp)
  target_include_directories(oxrmp_native_guest_story_adopt PRIVATE adapters/openxray16
    "${XRAY_SOURCE_DIR}/Externals/luabind" "${XRAY_SOURCE_DIR}/Externals/LuaJIT/src")
  target_compile_definitions(oxrmp_native_guest_story_adopt PRIVATE LUABIND_DYNAMIC_LINK)
  target_compile_features(oxrmp_native_guest_story_adopt PRIVATE cxx_std_20)
  target_link_libraries(oxrmp_native_guest_story_adopt PRIVATE xrLuabind xrLuaJIT)
  add_custom_target(oxrmp_check_guest_story_adopt COMMAND $<TARGET_FILE:oxrmp_native_guest_story_adopt>
    DEPENDS oxrmp_native_guest_story_adopt VERBATIM)
endif()

if(OXRMP_TESTS)
  add_executable(oxrmp_prepared_guest_pose tests/prepared_guest_pose.cpp)
  target_include_directories(oxrmp_prepared_guest_pose PRIVATE adapters/openxray16 core/include)
  target_compile_features(oxrmp_prepared_guest_pose PRIVATE cxx_std_17)
  add_test(NAME prepared_guest_pose_refresh COMMAND oxrmp_prepared_guest_pose)
  add_executable(oxrmp_prepared_guest_view tests/prepared_guest_view.cpp)
  target_include_directories(oxrmp_prepared_guest_view PRIVATE adapters/openxray16 core/include)
  target_compile_features(oxrmp_prepared_guest_view PRIVATE cxx_std_17)
  add_test(NAME prepared_guest_native_view_contract COMMAND oxrmp_prepared_guest_view)
endif()

if(OXRMP_PERSISTENT_GUEST_FRONTEND)
  add_compile_definitions(OXRMP_PERSISTENT_GUEST_FRONTEND=1)
endif()
if(OXRMP_TESTS)
  add_executable(oxrmp_persistent_guest_frontend_gate tests/persistent_guest_frontend_gate.cpp)
  target_include_directories(oxrmp_persistent_guest_frontend_gate PRIVATE adapters/openxray16)
  target_compile_features(oxrmp_persistent_guest_frontend_gate PRIVATE cxx_std_17)
  add_test(NAME persistent_guest_frontend_gate COMMAND oxrmp_persistent_guest_frontend_gate)
endif()
if(OXRMP_TESTS AND Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/engines/openxray16/src/xrEngine/xr_object_list.cpp")
  if(OXRMP_PERSISTENT_GUEST_FRONTEND)
    set(_oxrmp_persistent_guest_frontend_mode fixture)
  else()
    set(_oxrmp_persistent_guest_frontend_mode default)
  endif()
  add_test(NAME persistent_guest_frontend_overlay_source
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_persistent_guest_frontend_overlay.py"
      --engine "${CMAKE_CURRENT_SOURCE_DIR}/engines/openxray16" --mode "${_oxrmp_persistent_guest_frontend_mode}")
endif()

if(OXRMP_TESTS)
  add_executable(oxrmp_prepared_guest_scene_rows tests/prepared_guest_scene_rows.cpp)
  target_include_directories(oxrmp_prepared_guest_scene_rows PRIVATE adapters/openxray16)
  target_compile_features(oxrmp_prepared_guest_scene_rows PRIVATE cxx_std_17)
  add_test(NAME prepared_guest_scene_row_ownership COMMAND oxrmp_prepared_guest_scene_rows)
endif()

# Keep every Registry TU in this matched fixture on the same layout.
if(OXRMP_NATIVE_GUEST_HOST_PARTICIPANT_FIXTURE)
  add_compile_definitions(OXRMP_NATIVE_GUEST_HOST_PARTICIPANT_FIXTURE=1)
endif()

# Opt-in selective host native ownership. Real stock map coexistence and
# reversible registration; source gate checks that private row stays inert.
if(OXRMP_TESTS AND Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/engines/openxray16/src/xrEngine/xr_object_list.cpp" AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/enet/CMakeLists.txt")
  add_test(NAME host_native_participant_source COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/host_native_participant_source.py")
endif()
if(OXRMP_NATIVE_GUEST_HOST_PARTICIPANT_FIXTURE AND TARGET xrGame AND CMAKE_SYSTEM_NAME STREQUAL "Linux" AND BUILD_SHARED_LIBS)
  add_executable(oxrmp_native_host_participant_row EXCLUDE_FROM_ALL tests/native_host_participant_row.cpp)
  target_include_directories(oxrmp_native_host_participant_row PRIVATE adapters/openxray16
    "$<TARGET_PROPERTY:xrGame,INCLUDE_DIRECTORIES>" "${XRAY_SOURCE_DIR}/Externals")
  target_compile_definitions(oxrmp_native_host_participant_row PRIVATE XRGAME_EXPORTS DECLARE_SPECIALIZATION PURE_DYNAMIC_CAST)
  target_link_libraries(oxrmp_native_host_participant_row PRIVATE xrGame oxrmp_core "$<TARGET_PROPERTY:xrGame,LINK_LIBRARIES>")
  add_custom_target(oxrmp_check_host_participant_row COMMAND $<TARGET_FILE:oxrmp_native_host_participant_row>
    DEPENDS oxrmp_native_host_participant_row VERBATIM)
endif()

# Extract actual private persistent owner orchestration against native-resource
# spies; the linked native fixture separately checks real actor/body/registry.
if(OXRMP_TESTS AND Python3_Interpreter_FOUND AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
  add_test(NAME persistent_guest_owner_order COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/persistent_guest_owner.py")
endif()

if(OXRMP_NATIVE_GUEST_HOST_RESOURCES_FIXTURE)
  add_compile_definitions(OXRMP_NATIVE_GUEST_HOST_RESOURCES_FIXTURE=1)
endif()
if(OXRMP_TESTS AND Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/engines/openxray16/src/xrEngine/xr_collide_form.cpp" AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/enet/CMakeLists.txt")
  add_test(NAME host_native_resources_source COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/host_native_resources_source.py")
endif()
if(OXRMP_TESTS AND Python3_Interpreter_FOUND)
  add_test(NAME native_host_resources_fixture_build_plan COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/native_host_resources_fixture_build_plan.py")
endif()

if(OXRMP_TESTS)
  add_executable(oxrmp_native_guest_motion tests/native_guest_motion.cpp)
  target_include_directories(oxrmp_native_guest_motion PRIVATE adapters/openxray16 core/include)
  target_compile_features(oxrmp_native_guest_motion PRIVATE cxx_std_17)
  add_test(NAME native_guest_motion_closed_input COMMAND oxrmp_native_guest_motion)
  add_executable(oxrmp_native_host_participant_owners tests/native_host_participant_owners.cpp)
  target_include_directories(oxrmp_native_host_participant_owners PRIVATE adapters/openxray16 core/include)
  target_compile_features(oxrmp_native_host_participant_owners PRIVATE cxx_std_17)
  add_test(NAME native_host_participant_owner_claims COMMAND oxrmp_native_host_participant_owners)
  add_executable(oxrmp_managed_actor_accuracy tests/managed_actor_accuracy.cpp)
  target_include_directories(oxrmp_managed_actor_accuracy PRIVATE core/include)
  target_compile_features(oxrmp_managed_actor_accuracy PRIVATE cxx_std_17)
  add_test(NAME managed_actor_accuracy COMMAND oxrmp_managed_actor_accuracy)
endif()
if(OXRMP_TESTS AND Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/engines/openxray16/src/xrGame/Actor_Weapon.cpp")
  add_test(NAME managed_actor_accuracy_source COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_managed_actor_accuracy.py"
    "${CMAKE_CURRENT_SOURCE_DIR}/engines/openxray16")
endif()
if(OXRMP_TESTS AND Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/engines/openxray16/src/xrGame/Actor_Movement.cpp")
  if(OXRMP_NATIVE_GUEST_MOTION)
    set(_oxrmp_native_guest_motion_mode fixture)
  else()
    set(_oxrmp_native_guest_motion_mode default)
  endif()
  add_test(NAME native_guest_motion_overlay_source COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_native_guest_motion_source.py"
    --engine "${CMAKE_CURRENT_SOURCE_DIR}/engines/openxray16" --mode "${_oxrmp_native_guest_motion_mode}")
endif()

if(OXRMP_TESTS AND Python3_Interpreter_FOUND)
  add_test(NAME managed_host_frame_source COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_managed_host_frame.py")
endif()
if(OXRMP_TESTS AND Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/engines/openxray16/src/xrGame/ActorAnimation.cpp")
  add_test(NAME stock_actor_weapon_visual_source COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_stock_actor_weapon_visual.py"
    --engine "${CMAKE_CURRENT_SOURCE_DIR}/engines/openxray16")
endif()

if(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
  add_compile_definitions(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE=1)
endif()
if(OXRMP_TESTS AND Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/engines/openxray16/src/xrPhysics/PHActorCharacter.cpp" AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/enet/CMakeLists.txt")
  add_test(NAME host_native_body_source COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/host_native_body_source.py")
endif()
if(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE AND TARGET xrGame AND CMAKE_SYSTEM_NAME STREQUAL "Linux" AND BUILD_SHARED_LIBS)
  add_executable(oxrmp_native_host_body_solver EXCLUDE_FROM_ALL tests/native_host_body_solver.cpp)
  target_include_directories(oxrmp_native_host_body_solver PRIVATE adapters/openxray16
    "$<TARGET_PROPERTY:xrGame,INCLUDE_DIRECTORIES>" "${XRAY_SOURCE_DIR}/Externals")
  target_compile_definitions(oxrmp_native_host_body_solver PRIVATE XRGAME_EXPORTS DECLARE_SPECIALIZATION PURE_DYNAMIC_CAST)
  target_link_libraries(oxrmp_native_host_body_solver PRIVATE xrGame oxrmp_core "$<TARGET_PROPERTY:xrGame,LINK_LIBRARIES>")
  add_custom_target(oxrmp_check_host_body_solver COMMAND $<TARGET_FILE:oxrmp_native_host_body_solver>
    DEPENDS oxrmp_native_host_body_solver VERBATIM)
endif()

if(OXRMP_TESTS)
  add_executable(oxrmp_prepared_guest_solved_pose tests/prepared_guest_solved_pose.cpp)
  target_include_directories(oxrmp_prepared_guest_solved_pose PRIVATE adapters/openxray16 core/include)
  target_compile_features(oxrmp_prepared_guest_solved_pose PRIVATE cxx_std_17)
  add_test(NAME prepared_guest_solved_pose COMMAND oxrmp_prepared_guest_solved_pose)
endif()

if(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
  add_compile_definitions(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE=1)
endif()
if(OXRMP_TESTS AND Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/engines/openxray16/src/xrPhysics/PHWorld.cpp")
  if(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    set(_oxrmp_primary_contact_mode fixture)
  else()
    set(_oxrmp_primary_contact_mode default)
  endif()
  add_test(NAME host_native_primary_contact_source COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_host_primary_contact.py"
    --engine "${CMAKE_CURRENT_SOURCE_DIR}/engines/openxray16" --mode "${_oxrmp_primary_contact_mode}")
endif()
if(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE AND TARGET xrGame AND CMAKE_SYSTEM_NAME STREQUAL "Linux" AND BUILD_SHARED_LIBS)
  add_executable(oxrmp_native_host_primary_contact EXCLUDE_FROM_ALL tests/native_host_primary_contact.cpp)
  target_include_directories(oxrmp_native_host_primary_contact PRIVATE adapters/openxray16
    "$<TARGET_PROPERTY:xrGame,INCLUDE_DIRECTORIES>" "${XRAY_SOURCE_DIR}/Externals")
  target_compile_definitions(oxrmp_native_host_primary_contact PRIVATE XRGAME_EXPORTS DECLARE_SPECIALIZATION PURE_DYNAMIC_CAST)
  target_link_libraries(oxrmp_native_host_primary_contact PRIVATE xrGame oxrmp_core "$<TARGET_PROPERTY:xrGame,LINK_LIBRARIES>")
  add_custom_target(oxrmp_check_host_primary_contact COMMAND $<TARGET_FILE:oxrmp_native_host_primary_contact>
    DEPENDS oxrmp_native_host_primary_contact VERBATIM)
endif()

if(OXRMP_TESTS)
  add_executable(oxrmp_managed_view_input tests/managed_view_input.cpp)
  target_include_directories(oxrmp_managed_view_input PRIVATE adapters/openxray16 core/include)
  target_compile_features(oxrmp_managed_view_input PRIVATE cxx_std_17)
  add_test(NAME managed_view_input COMMAND oxrmp_managed_view_input)
  if(Python3_Interpreter_FOUND)
    add_test(NAME managed_view_input_source COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_managed_view_input.py")
  endif()
endif()
