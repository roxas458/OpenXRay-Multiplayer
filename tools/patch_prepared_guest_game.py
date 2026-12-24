"""Pinned full-source-only client Game resource construction. No admission.
The ordinary patch leaves stock Game/scheduler sources and ABI untouched.
"""
from patch_prepared_guest_actor import replace

def edits(root, prior):
    out={}
    game=root/"src/xrGame"
    engine=root/"src/xrEngine"
    seed="oxrmp::guest_game::Seed"
    declaration="namespace oxrmp::guest_game { struct Seed; }\n"

    path=engine/"ISheduled.h"
    data=replace(path.read_bytes(),"    u32 b_locked : 1;", "    u32 b_locked : 1;\n    // Reserved bit used only by the explicit full-source Game fixture.\n    u32 oxrmp_prepared_game : 1;", "private Game scheduler role")
    data=replace(data,"protected:\n    virtual void shedule_register();", "protected:\n    explicit ScheduledBase(bool detached_preparation);\n    virtual void shedule_register();", "prepared scheduler constructor")
    out[path]=data
    path=engine/"ISheduled.cpp"
    data=replace(path.read_bytes(),"    shedule.b_locked = false;", "    shedule.b_locked = false;\n    shedule.oxrmp_prepared_game = false;", "ordinary stock scheduler default")
    data=replace(data,"ScheduledBase::~ScheduledBase()\n{", "ScheduledBase::ScheduledBase(bool detached_preparation) : ScheduledBase()\n{\n    shedule.oxrmp_prepared_game = detached_preparation;\n    if (detached_preparation) shedule.b_RT = false;\n}\n\nScheduledBase::~ScheduledBase()\n{", "prepared scheduler teardown role")
    # The existing release dtor queues Unregister even if no scheduling was
    # ever registered. Other scheduler clients retain their original path.
    data=replace(data,"// XXX: WTF???", "    if (shedule.oxrmp_prepared_game) return;\n\n// XXX: WTF???", "prepared scheduler never enqueues stale pointer")
    for name in ("register","unregister"):
        data=replace(data,"void ScheduledBase::shedule_"+name+"() { Engine.Sheduler."+name.capitalize()+"(this); }", "void ScheduledBase::shedule_"+name+"() { R_ASSERT(!shedule.oxrmp_prepared_game); Engine.Sheduler."+name.capitalize()+"(this); }", "prepared scheduler explicit no callback")
    out[path]=data

    path=game/"player_account.h"
    data=replace(path.read_bytes(),"class player_account\n{",declaration+"struct game_PlayerState;\n\nclass player_account\n{\n    friend struct game_PlayerState;\n    explicit player_account(const "+seed+"&);", "offline seed-only account constructor")
    out[path]=data
    path=game/"player_account.cpp"
    data=replace(path.read_bytes(),"void player_account::load_account()", "player_account::player_account(const "+seed+"&)\n    : m_player_name(\"\"), m_clan_name(\"\"), m_profile_id(0), m_clan_leader(false), m_online_account(false) {}\n\nvoid player_account::load_account()", "offline seed account no menu/profile")
    out[path]=data
    path=game/"game_base.h"
    data=replace(path.read_bytes(),"    explicit game_PlayerState(NET_Packet* account_info);", "    explicit game_PlayerState(NET_Packet* account_info);\n    explicit game_PlayerState(const "+seed+"& seed);", "typed local participant state")
    data=replace(data,"    virtual void switch_Phase(u32 new_phase);", "    explicit game_GameState(const "+seed+"& seed);\n    virtual void switch_Phase(u32 new_phase);", "typed host clock base constructor")
    out[path]=data
    path=game/"game_base.cpp"
    data=replace(path.read_bytes(), '#include "game_base.h"', '#include "game_base.h"\n#include "prepared_guest_game_seed.hpp"', "typed Game seed include")
    data=replace(data,"void game_PlayerState::clear()", """game_PlayerState::game_PlayerState(const oxrmp::guest_game::Seed& seed)
    : team(0), m_iRivalKills(0), m_iSelfKills(0), m_iTeamKills(0), m_iKillsInRowCurr(0),
      m_iKillsInRowMax(0), m_iDeaths(0), money_for_round(0), experience_Real(0), experience_New(0),
      rank(0), af_count(0), flags__(GAME_PLAYER_FLAG_SKIP), ping(0), GameID(UINT16_MAX),
      lasthitter(0), lasthitweapon(0), skin(0), RespawnTime(0), DeathTime(0), money_delta(0),
      m_bCurrentVoteAgreed(2), money_added(0), m_bPayForSpawn(false), m_online_time(0),
      m_account(seed), m_player_ip(""), m_player_digest(""),
      m_s16LastSRoint(-1), LastBuyAcount(0), m_bClearRun(false)
{
    // The seed names an observed dormant host owner; this offline local
    // PlayerState still has no installed native actor identity. No real account load or synthetic NET_Packet is performed.
    R_ASSERT(oxrmp::guest_game::valid(seed));
}

void game_PlayerState::clear()""", "private exact PlayerState no GameReady or profile")
    data=replace(data,"CLASS_ID game_GameState::getCLASS_ID", """game_GameState::game_GameState(const oxrmp::guest_game::Seed& seed)
    : m_type(eGameIDSingle), m_phase(seed.clock.phase), m_round(seed.clock.round),
      m_start_time(UINT32_MAX), m_round_start_time(UINT32_MAX),
      m_round_start_time_str{}, m_qwStartProcessorTime(0), m_qwStartGameTime(seed.clock.game_ms),
      m_fTimeFactor(seed.clock.game_factor), m_qwEStartProcessorTime(0),
      m_qwEStartGameTime(seed.clock.environment_ms), m_fETimeFactor(seed.clock.environment_factor)
{
    // The prepared client subclass overrides all clock getters/setters.
    // There is no local server-time offset or ticking ALife in this role.
    // Host elapsed time is not a local stock phase-start tick. Dormant
    // StartTime() is deliberately unavailable, with these sentinel fields.
    R_ASSERT(oxrmp::guest_game::valid(seed));
}

CLASS_ID game_GameState::getCLASS_ID""", "Game base without Level::timeServer_Async")
    out[path]=data
    path=game/"game_cl_base.h"
    data=replace(path.read_bytes(),"protected:\n    CUIGameCustom* m_game_ui_custom;", "protected:\n    explicit game_cl_GameState(const "+seed+"& seed);\n    CUIGameCustom* m_game_ui_custom;", "explicit detached game_cl_GameState role")
    out[path]=data
    path=game/"game_cl_base.cpp"
    data=replace(path.read_bytes(), '#include "game_cl_base.h"', '#include "game_cl_base.h"\n#include "prepared_guest_game_seed.hpp"', "client seed include")
    data=replace(data,"game_cl_GameState::~game_cl_GameState()", """game_cl_GameState::game_cl_GameState(const oxrmp::guest_game::Seed& seed)
    : game_GameState(seed), ScheduledBase(true), m_game_type_name(GameTypeToString(eGameIDSingle, false)),
      m_game_ui_custom(nullptr), m_u16VotingEnabled(0), m_bServerControlHits(true),
      local_svdpnid(0), local_player(xr_new<game_PlayerState>(seed)), m_WeaponUsageStatistic(nullptr)
{
    // No MainMenu account, stat worker, scheduling, stock type-name
    // transition, stock game creation/loading or server player callback.
}

game_cl_GameState::~game_cl_GameState()""", "native typed local player and scheduler-free Game")
    data=replace(data,"    shedule_unregister();\n    xr_delete(m_WeaponUsageStatistic);", "    if (!shedule.oxrmp_prepared_game) shedule_unregister();\n    xr_delete(m_WeaponUsageStatistic);", "ordinary game schedule dtor guard")
    out[path]=data
    path=game/"game_cl_single.h"
    data=replace(path.read_bytes(),"    typedef game_cl_GameState inherited;\n\npublic:", "    typedef game_cl_GameState inherited;\n\nprotected:\n    explicit game_cl_Single(const "+seed+"& seed);\n\npublic:", "stock single-type role constructor")
    out[path]=data
    path=game/"game_cl_single.cpp"
    data=replace(prior[path],"game_cl_Single::game_cl_Single() {}", "game_cl_Single::game_cl_Single() {}\ngame_cl_Single::game_cl_Single(const "+seed+"& seed) : game_cl_GameState(seed) {}", "actual single type, no stock game factory")
    out[path]=data+b'\n#include "prepared_guest_game_context.inc"\n'
    return out
