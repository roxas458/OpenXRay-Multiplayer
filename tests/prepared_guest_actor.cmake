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
