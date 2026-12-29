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
assert 'purpose==Purpose::stock_sight&&f.nonhostile&&!f.hostile' in policy
assert 'if(f.primary_visible)return false;' in policy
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
assert 'const bool primary_visible=npc.memory().visual().visible_right_now(g_actor);' in att
assert 'look_current(npc,point,policy::Purpose::hostile_action)' in native
assert 'look_current(npc,point,policy::Purpose::stock_sight)' in native
weapon=native[native.index('WeaponGoal weapon_goal'):native.index('std::optional<SelectedThreat> select_monster_threat(')]
assert 'sight_look(' not in weapon and 'Fvector point{};if(!look(npc,point))' in weapon
assert 'set_goal' not in att and 'u_EventSend' not in att
exact=native[native.index('bool exact_frame_body('):native.index('std::optional<policy::Vec> attention(')]
for fact in ('solved.step==frame.step','native_guest_actor::same_identity(frame.actor,pose)','frame.actor.body==pose.body','frame.actor.pitch==pose.pitch',
             'guest.ID()==pose.id','entity.ID==pose.id','!guest.spatial.node_ptr','!Level().Objects.net_Find(guest.ID())'):
    assert fact in exact,fact
refresh=native[native.index('void refresh_owner_frame()'):native.index('bool look_current(')]
for fact in ('visit_managed_sensory_party','solved.step,g_pGameLevel','exact_frame_body(guest,entity,pose,solved,frame)',
             'form->Owner()!=static_cast<const IGameObject*>(&guest)','form->OXRMP_RefreshManagedProjectile(pose.birth,solved.step,Device.dwFrame)',
             'if(complete&&!malformed&&!collected.empty())sensory_hints=std::move(collected)'):
    assert fact in refresh,fact
assert refresh.index('exact_frame_body(')<refresh.index('form->OXRMP_RefreshManagedProjectile(')<refresh.index('sensory_hints=std::move(collected)')
for beginning,ending in (('std::optional<SelectedThreat> select_monster_threat(','bool monster_threat('),('bool monster_notice(','bool stock_melee_marker('),('bool stock_melee_marker(',None)):
    part=native[native.index(beginning):native.index(ending) if ending else len(native)]
    assert 'exact_frame_body(guest,entity,pose,solved,frame)' in part,beginning
assert 'ccf->OXRMP_RefreshManagedProjectile(pose.birth,solved.step,Device.dwFrame)' in projectile
assert 'oxrmp_managed_birth==birth&&oxrmp_managed_step==step&&oxrmp_managed_frame==frame' in form
assert form.index('if(!birth||!step||(oxrmp_managed_birth')<form.index('BuildTopLevel(); BuildState();')<form.index('oxrmp_managed_birth=birth;oxrmp_managed_step=step;oxrmp_managed_frame=frame;')
# Four-player sight is a separate exact native cohort, not attack scope.
registry=(r/'adapters/openxray16/native_guest_registry.hpp').read_text()
runtime=(r/'adapters/openxray16/native_guest_host_runtime.hpp').read_text()
visual=registry.split('bool visit_managed_solved(',1)[1].split('bool visit_managed_attention(',1)[0]
assert 'row&&row->managed;})>1)return false;' in visual
solo=registry.split('bool visit_managed_attention(',1)[1].split('bool visit_managed_sensory_party(',1)[0]
assert 'return after&&after->solved==initial->solved' in solo and 'native_guest_party_members' not in solo
cohort=registry.split('bool visit_managed_sensory_party(',1)[1].split('bool visit_single_managed_party(',1)[0]
for token in ('endpoint_.native_guest_party_members()','party->size()>bootstrap::max_managed_guests','prepared_clients_exact()',
              'frame_active_=true','verified_managed_motion_scope','acknowledged_motion','solved_body_observation',
              'member.acknowledged.scope.identity','initial->solved.role','initial->solved.step','member.binding',
              'same_owner(a.acknowledged.scope,b.acknowledged.scope)','native_guest_actor::same_identity(*pose,w.pose)',
              'actual->sample==w.initial.sample','guest_story::native::verified_scope(ticket,proof).has_value()==w.admitted',
              'static_cast<const CActor&>','static_cast<const CSE_ALifeCreatureActor&>','w.admitted',
              'same_party()||!std::all_of(witnessed.begin(),witnessed.end(),current)'):
    assert token in cohort,token
assert 'native_guest_only_party_member(expected)' in registry
guard=runtime.split('bool visit_managed_sensory_party(',1)[1].split('bool visit_single_managed_party(',1)[0]
assert 'owner_.frame(' in guard and 'n==expected.size()&&same_party()' in guard
selection=native.split('select_sensory_candidate(CCustomMonster& npc',1)[1].split('bool look_current(',1)[0]
for token in ('const auto frames=sensory_hints','visit_managed_sensory_party','exact_frame_body(guest,entity,pose,solved,frames[n])',
              'seen[n]=true','!seen[i]','sensory_hints[i].step!=frames[i].step','form->_RayQuery(ray,hits)',
              'c.rank.member==pose.member','rig->LL_GetBoneVisible(u16(hit.element))','c.blocked=true','policy::better(c.rank,best->rank)',
              'Purpose::stock_sight','stalker_sight_incarnation(npc,*proof,purpose,epoch)!=incarnation'):
    assert token in selection,token
assert 'if(purpose==policy::Purpose::stock_sight)return cohort_stalker_sight(npc,point);' in native
notice=native.split('bool monster_notice(',1)[1].split('bool stock_melee_marker(',1)[0]
assert 'select_sensory_point(monster' in notice and 'monster.EnemyMan.is_enemy(&guest)' in notice
for restricted in ('record_managed_melee','record_managed_projectile','ACT_ATTACK','set_goal(','u_EventSend(','set_target_point'):
    assert restricted not in selection and restricted not in notice,restricted
assert 'candidate.member<selected.member' in policy and 'candidate.hostile!=selected.hostile' in policy
print('MANAGED_PARTY_NATIVE_SIGHT_SOURCE_OK full acknowledged native cohort, actual private occlusion and deterministic hostile-first head/look; ordinary melee has separate exact selected-owner receiver')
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
