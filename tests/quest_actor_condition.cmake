if(OXRMP_TESTS)
  add_executable(oxrmp_quest_actor_condition tests/quest_actor_condition.cpp)
  target_include_directories(oxrmp_quest_actor_condition PRIVATE adapters/openxray16)
  target_link_libraries(oxrmp_quest_actor_condition PRIVATE oxrmp_core)
  add_test(NAME quest_actor_context_is_not_execution COMMAND oxrmp_quest_actor_condition)
endif()
if(TARGET xrGame AND CMAKE_SYSTEM_NAME STREQUAL "Linux" AND BUILD_SHARED_LIBS)
  add_executable(oxrmp_native_quest_actor_condition EXCLUDE_FROM_ALL tests/native_quest_actor_condition.cpp)
  target_include_directories(oxrmp_native_quest_actor_condition PRIVATE adapters/openxray16
    "$<TARGET_PROPERTY:xrGame,INCLUDE_DIRECTORIES>" "${XRAY_SOURCE_DIR}/Externals")
  target_compile_definitions(oxrmp_native_quest_actor_condition PRIVATE XRGAME_EXPORTS DECLARE_SPECIALIZATION PURE_DYNAMIC_CAST)
  target_link_libraries(oxrmp_native_quest_actor_condition PRIVATE xrGame oxrmp_net "$<TARGET_PROPERTY:xrGame,LINK_LIBRARIES>")
  add_custom_target(oxrmp_check_quest_actor_condition COMMAND $<TARGET_FILE:oxrmp_native_quest_actor_condition>
    DEPENDS oxrmp_native_quest_actor_condition VERBATIM)
endif()
if(OXRMP_TESTS)
  add_executable(oxrmp_quest_actor_dispatch tests/quest_actor_dispatch.cpp)
  target_include_directories(oxrmp_quest_actor_dispatch PRIVATE adapters/openxray16)
  target_link_libraries(oxrmp_quest_actor_dispatch PRIVATE oxrmp_core)
  add_test(NAME quest_authored_participant_predicates COMMAND oxrmp_quest_actor_dispatch)
endif()
if(TARGET xrLuaJIT)
  add_executable(oxrmp_native_stock_lua_actor_context EXCLUDE_FROM_ALL tests/native_stock_lua_actor_context.cpp)
  target_link_libraries(oxrmp_native_stock_lua_actor_context PRIVATE xrLuaJIT)
  target_compile_definitions(oxrmp_native_stock_lua_actor_context PRIVATE
    OXRMP_PINNED_XR_LOGIC="${XRAY_SOURCE_DIR}/res/gamedata/scripts/xr_logic.script")
  add_custom_target(oxrmp_check_stock_lua_actor_context COMMAND $<TARGET_FILE:oxrmp_native_stock_lua_actor_context>
    DEPENDS oxrmp_native_stock_lua_actor_context VERBATIM)
endif()

# Research-only exact pinned stock condlist context. Never installed or linked
# into xrGame; does not activate a quest or alter the pinned source tree.
if(TARGET xrLuaJIT)
  find_package(Python3 COMPONENTS Interpreter QUIET)
  if(Python3_Interpreter_FOUND)
    set(_participant_fixture "${CMAKE_CURRENT_BINARY_DIR}/xr_logic_participant_fixture.script")
    add_custom_command(OUTPUT "${_participant_fixture}"
      COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/prepare_participant_logic.py"
        "${XRAY_SOURCE_DIR}/res/gamedata/scripts/xr_logic.script" "${_participant_fixture}"
      DEPENDS "${XRAY_SOURCE_DIR}/res/gamedata/scripts/xr_logic.script"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/prepare_participant_logic.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/participant_condlist_context.lua" VERBATIM)
    add_executable(oxrmp_native_stock_participant_condlist EXCLUDE_FROM_ALL tests/native_stock_participant_condlist.cpp)
    target_link_libraries(oxrmp_native_stock_participant_condlist PRIVATE xrLuaJIT)
    add_custom_target(oxrmp_check_stock_participant_condlist_research
      COMMAND $<TARGET_FILE:oxrmp_native_stock_participant_condlist> "${_participant_fixture}"
      DEPENDS oxrmp_native_stock_participant_condlist "${_participant_fixture}" VERBATIM)
  endif()
endif()

# Research-only actual native registry + detached CSE custody transaction.
# Neither this target nor its fixture provider is linked into gameplay.
if(TARGET xrGame AND CMAKE_SYSTEM_NAME STREQUAL "Linux" AND BUILD_SHARED_LIBS)
  add_executable(oxrmp_native_authored_quest_transaction EXCLUDE_FROM_ALL tests/native_authored_quest_transaction.cpp)
  target_include_directories(oxrmp_native_authored_quest_transaction PRIVATE adapters/openxray16
    "$<TARGET_PROPERTY:xrGame,INCLUDE_DIRECTORIES>" "${XRAY_SOURCE_DIR}/Externals")
  target_compile_definitions(oxrmp_native_authored_quest_transaction PRIVATE XRGAME_EXPORTS DECLARE_SPECIALIZATION PURE_DYNAMIC_CAST)
  target_link_libraries(oxrmp_native_authored_quest_transaction PRIVATE xrGame oxrmp_core "$<TARGET_PROPERTY:xrGame,LINK_LIBRARIES>")
  add_custom_target(oxrmp_check_authored_quest_transaction COMMAND $<TARGET_FILE:oxrmp_native_authored_quest_transaction>
    DEPENDS oxrmp_native_authored_quest_transaction VERBATIM)
endif()

if(OXRMP_TESTS)
  add_executable(oxrmp_typed_stock_quest tests/typed_stock_quest.cpp)
  target_include_directories(oxrmp_typed_stock_quest PRIVATE adapters/openxray16)
  target_link_libraries(oxrmp_typed_stock_quest PRIVATE oxrmp_core Threads::Threads)
  add_test(NAME typed_stock_quest_contract COMMAND oxrmp_typed_stock_quest)
  if(Python3_Interpreter_FOUND)
    add_test(NAME typed_stock_quest_native_source COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_typed_stock_quest.py")
  endif()
endif()
if(OXRMP_TESTS)
  add_executable(oxrmp_stock_dialogue_graph tests/stock_dialogue_graph.cpp)
  target_include_directories(oxrmp_stock_dialogue_graph PRIVATE adapters/openxray16)
  target_link_libraries(oxrmp_stock_dialogue_graph PRIVATE oxrmp_core Threads::Threads)
  add_test(NAME stock_dialogue_graph_contract COMMAND oxrmp_stock_dialogue_graph)
  # These two offline stress fixtures deliberately retain many independent
  # pre/post snapshots through the end of one test function. In MSVC Debug
  # even a disengaged optional<Pending> embeds a full Snapshot (two per
  # Gate); dialogue Step return temporaries embed a full Definition as well.
  # Reserve (do not pre-commit) stack for these test processes only. Do not
  # change the engine, native link settings, or other tests' stack limits.
  if(MSVC)
    foreach(_quest_fixture IN ITEMS oxrmp_typed_stock_quest oxrmp_stock_dialogue_graph)
      target_link_options(${_quest_fixture} PRIVATE "/STACK:16777216")
    endforeach()
  endif()
  if(TARGET oxrmp_net)
    add_executable(oxrmp_private_dialogue_enet tests/private_dialogue_enet.cpp)
    target_link_libraries(oxrmp_private_dialogue_enet PRIVATE oxrmp_net)
    add_test(NAME private_dialogue_enet COMMAND oxrmp_private_dialogue_enet)
  endif()
endif()
if(OXRMP_PREPARED_GUEST_GAME_CONTEXT AND TARGET xrGame AND CMAKE_SYSTEM_NAME STREQUAL "Linux" AND BUILD_SHARED_LIBS)
  add_executable(oxrmp_native_typed_stock_metadata EXCLUDE_FROM_ALL tests/native_typed_stock_metadata.cpp)
  target_include_directories(oxrmp_native_typed_stock_metadata PRIVATE adapters/openxray16
    "$<TARGET_PROPERTY:xrGame,INCLUDE_DIRECTORIES>" "${XRAY_SOURCE_DIR}/Externals")
  target_compile_definitions(oxrmp_native_typed_stock_metadata PRIVATE XRGAME_EXPORTS DECLARE_SPECIALIZATION PURE_DYNAMIC_CAST OXRMP_PREPARED_GUEST_GAME_CONTEXT=1)
  target_link_libraries(oxrmp_native_typed_stock_metadata PRIVATE xrGame oxrmp_core "$<TARGET_PROPERTY:xrGame,LINK_LIBRARIES>")
  add_custom_target(oxrmp_check_typed_stock_metadata COMMAND $<TARGET_FILE:oxrmp_native_typed_stock_metadata>
    DEPENDS oxrmp_native_typed_stock_metadata VERBATIM)
endif()

# Actual linked pinned LuaJIT closure inspection. No retail assets or game VM
# callback execution; no heavy xrGame compile is required for this fixture.
if(TARGET xrLuaJIT)
  add_executable(oxrmp_native_stock_script_shape EXCLUDE_FROM_ALL tests/native_stock_script_shape.cpp)
  target_include_directories(oxrmp_native_stock_script_shape PRIVATE adapters/openxray16)
  target_link_libraries(oxrmp_native_stock_script_shape PRIVATE xrLuaJIT)
  add_custom_target(oxrmp_check_stock_script_shape
    COMMAND $<TARGET_FILE:oxrmp_native_stock_script_shape>
    DEPENDS oxrmp_native_stock_script_shape VERBATIM)
endif()

if(OXRMP_TESTS)
  add_executable(oxrmp_remote_native_owner_startup tests/remote_native_owner_startup.cpp)
  target_include_directories(oxrmp_remote_native_owner_startup PRIVATE adapters/openxray16)
  target_link_libraries(oxrmp_remote_native_owner_startup PRIVATE oxrmp_core Threads::Threads)
  add_test(NAME remote_native_owner_group_contract COMMAND oxrmp_remote_native_owner_startup)
endif()
