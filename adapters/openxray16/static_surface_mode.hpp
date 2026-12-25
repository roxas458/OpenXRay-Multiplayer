#pragma once
#include <cstdlib>
#include <string_view>
namespace oxrmp::static_surface {
inline bool option(const char* key)noexcept{const char* s=std::getenv(key);return s&&std::string_view(s)=="1";}
inline bool enabled()noexcept{return option("OXRMP_LOCAL_STATIC_MAP");}
inline bool control_requested()noexcept{return enabled()&&option("OXRMP_LOCAL_CONTROL_OBSERVER");}
inline bool actions_requested()noexcept{return control_requested()&&option("OXRMP_OBSERVER_ACTIONS");}
inline bool native_actor_requested()noexcept{
#if defined(OXRMP_PREPARED_GUEST_ACTOR)
    return actions_requested()&&option("OXRMP_LOCAL_PREPARED_ACTOR");
#else
    return false;
#endif
}
inline bool native_game_requested()noexcept{
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
    return native_actor_requested()&&option("OXRMP_LOCAL_PREPARED_GAME");
#else
    return false;
#endif
}
inline bool native_physics_requested()noexcept{
#if defined(OXRMP_PREPARED_GUEST_PHYSICS)
    return native_game_requested()&&option("OXRMP_LOCAL_PREPARED_PHYSICS");
#else
    return false;
#endif
}
inline bool native_world_requested()noexcept{
#if defined(OXRMP_PREPARED_GUEST_WORLD)
    return native_physics_requested()&&option("OXRMP_LOCAL_PREPARED_WORLD");
#else
    return false;
#endif
}
inline bool native_body_requested()noexcept{
#if defined(OXRMP_PREPARED_GUEST_BODY)
    return native_world_requested()&&option("OXRMP_LOCAL_PREPARED_BODY");
#else
    return false;
#endif
}
inline bool native_persistent_requested()noexcept{
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
    return native_body_requested()&&option("OXRMP_LOCAL_PERSISTENT_GUEST");
#else
    return false;
#endif
}
// A managed-role request needs retained actual native resources and a separate
// host proof. Explicit dev opt-in only, not inferred from persistent viewer.
inline bool native_managed_requested()noexcept{return native_persistent_requested()&&option("OXRMP_LOCAL_MANAGED_GUEST");}
// The managed native frontend is itself explicit developmental opt-in.
// Automatic fresh-snapshot rejoin is enabled there unless locally disabled.
inline bool native_auto_rejoin_requested()noexcept {
    const auto* off=std::getenv("OXRMP_LOCAL_AUTO_REJOIN");
    return native_managed_requested()&&(!off||std::string_view(off)!="0");
}
inline bool spectator_requested()noexcept{return control_requested()||option("OXRMP_LOCAL_SPECTATOR");}
}
