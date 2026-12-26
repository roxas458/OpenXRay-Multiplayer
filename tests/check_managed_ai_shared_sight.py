"""Read-only actual stock head sight and exact same-solve CForm shared cache."""
from pathlib import Path
import sys
r=Path(__file__).resolve().parents[1]
policy=(r/'core/include/oxrmp/managed_ai_attention.hpp').read_text()
native=(r/'adapters/openxray16/managed_ai_attention_native.hpp').read_text()
projectile=(r/'adapters/openxray16/managed_projectile_native.hpp').read_text()
patch=(r/'tools/patch_managed_ai_attention.py').read_text()
form=(r/'tools/patch_managed_projectile.py').read_text()
assert 'enum class Purpose {hostile_action,stock_sight}' in policy
assert 'purpose==Purpose::stock_sight&&f.nonhostile&&!f.hostile&&!f.primary_visible' in policy
assert 'Purpose purpose=Purpose::hostile_action' in policy
assert 'managed_ai_attention_native::sight_look(object(), oxrmp_point)' in patch
assert 'SetPointLookAngles(oxrmp_point' in patch and 'SetFirePointLookAngles(oxrmp_point' not in patch
att=native[native.index('std::optional<policy::Vec> attention('):native.index('bool owned_threat(')]
for fact in ('CHARACTER_COMMUNITY::OXRMP_IndexCount()','GetGoodwill(npc.ID(),guest.ID())!=NEUTRAL_GOODWILL',
             'GetCommunityGoodwill(npc.Community(),guest.ID())!=NEUTRAL_GOODWILL','community==NO_GOODWILL','npc.tfGetRelationType(&guest)',
             'community<NEUTRAL_GOODWILL&&(rel==ALife::eRelationTypeEnemy||rel==ALife::eRelationTypeWorstEnemy)',
             'purpose==policy::Purpose::stock_sight&&community>=NEUTRAL_GOODWILL','rel==ALife::eRelationTypeFriend||rel==ALife::eRelationTypeNeutral',
             'npc.memory().visual().visible_right_now(g_actor)','hostile?24.:8.,purpose','exact_frame_body(guest,entity,pose,solved,frame)'):
    assert fact in att,fact
assert 'look_current(npc,point,policy::Purpose::hostile_action)' in native
assert 'look_current(npc,point,policy::Purpose::stock_sight)' in native
weapon=native[native.index('WeaponGoal weapon_goal'):native.index('bool monster_threat(')]
assert 'sight_look(' not in weapon and 'Fvector point{};if(!look(npc,point))' in weapon
assert 'set_goal' not in att and 'u_EventSend' not in att
exact=native[native.index('bool exact_frame_body('):native.index('std::optional<policy::Vec> attention(')]
for fact in ('solved.step==frame.step','native_guest_actor::same_identity(frame.actor,pose)','frame.actor.body==pose.body','frame.actor.pitch==pose.pitch',
             'guest.ID()==pose.id','entity.ID==pose.id','!guest.spatial.node_ptr','!Level().Objects.net_Find(guest.ID())'):
    assert fact in exact,fact
refresh=native[native.index('void refresh_owner_frame()'):native.index('bool look_current(')]
for fact in ('visit_managed_attention','solved.step,g_pGameLevel','exact_frame_body(guest,entity,pose,solved,frame)',
             'form->Owner()!=static_cast<const IGameObject*>(&guest)','form->OXRMP_RefreshManagedProjectile(pose.birth,solved.step,Device.dwFrame)',
             'if(current&&observed)hint=std::move(observed)'):
    assert fact in refresh,fact
assert refresh.index('exact_frame_body(')<refresh.index('form->OXRMP_RefreshManagedProjectile(')<refresh.index('hint=std::move(observed)')
for beginning,ending in (('bool monster_threat(','bool monster_notice('),('bool monster_notice(','bool stock_melee_marker('),('bool stock_melee_marker(',None)):
    part=native[native.index(beginning):native.index(ending) if ending else len(native)]
    assert 'exact_frame_body(guest,entity,pose,solved,frame)' in part,beginning
assert 'ccf->OXRMP_RefreshManagedProjectile(pose.birth,solved.step,Device.dwFrame)' in projectile
assert 'oxrmp_managed_birth==birth&&oxrmp_managed_step==step&&oxrmp_managed_frame==frame' in form
assert form.index('if(!birth||!step||(oxrmp_managed_birth')<form.index('BuildTopLevel(); BuildState();')<form.index('oxrmp_managed_birth=birth;oxrmp_managed_step=step;oxrmp_managed_frame=frame;')
if len(sys.argv)>1:
    engine=Path(sys.argv[1])/'src'
    cf=(engine/'xrEngine/xr_collide_form.cpp').read_text()
    sight=(engine/'xrGame/sight_action.cpp').read_text()
    rel=(engine/'xrGame/ai/stalker/ai_stalker_misc.cpp').read_text()
    assert 'dwFrame = Device.dwFrame;' in cf and 'const Fmatrix& L2W = owner->XFORM();' in cf
    assert 'if (dwFrame != Device.dwFrame)' in cf and 'if (dwFrameTL != Device.dwFrame)' in cf
    assert 'SetLessCoverLook(m_object->ai_location().level_vertex(), m_path)' in sight
    assert 'RELATION_REGISTRY().GetRelationType(static_cast<const CInventoryOwner*>(this), pOtherIO)' in rel
print('MANAGED_AI_SHARED_SIGHT_SOURCE_OK exact native friendly head-only sight, original hostile-only action and actual same-solve CForm refresh')
