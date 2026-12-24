// Included only in the optional matched full-kit Level.cpp. No Level/Game
// creation, actor install or HUD call is performed here. The exact detached
// Game must still match its seed while no Level or actor is installed.
#include "prepared_guest_task_role.hpp"
#include "prepared_guest_game_context.hpp"
#include <cstdlib>
namespace oxrmp::guest_task {
PreparedLevelRole::PreparedLevelRole(const guest_game::Prepared& prepared,const guest_game::Seed& seed)noexcept
    :scope_(seed,!GEnv.isDedicatedServer&&!g_pGameLevel&&!g_actor&&prepared.matches(seed)){}
PreparedLevelRole::~PreparedLevelRole()noexcept=default;
bool PreparedLevelRole::ready()const noexcept{return scope_.ready();}
bool PreparedLevelRole::consumed()const noexcept{return scope_.consumed();}
}
