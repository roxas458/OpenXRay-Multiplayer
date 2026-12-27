#!/usr/bin/env python3
"""Per-owner real HostParticipant lifecycle source regression (does not build)."""
from pathlib import Path
import sys
r=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else r/'engines/openxray16'
read=lambda p:(r/p).read_text()
impl=read('adapters/openxray16/native_host_participant.inc')
patch=read('tools/patch_host_participant.py')
resources=read('adapters/openxray16/native_host_resources.inc')
def ordered(s,*tokens):
    start=0
    for token in tokens:
        start=s.find(token,start)
        assert start>=0,token
        start+=len(token)
assert 'HostParticipant::reserve_owner(' in impl
bank=read('adapters/openxray16/native_host_participant_bank.hpp')
assert 'bootstrap::max_managed_guests' in bank and 'std::array<std::optional<Entry>,Capacity>' in bank
assert 'scope.same' in bank and 'registry.same' in bank and 'member==' in bank and 'birth==' in bank
assert 'level->Objects.OXRMP_HasHostParticipantRow()' not in impl
create=impl[impl.index('std::unique_ptr<HostParticipant> HostParticipant::create'):impl.index('bool HostParticipant::attach')]
ordered(create,'result->anchor()','result->reserve_owner(','new CActor(true)','a.CEntity::_construct()','result->refresh(pose)')
attach=impl[impl.index('bool HostParticipant::attach'):impl.index('bool HostParticipant::linked')]
ordered(attach,'owner_bank_exact(*level)','OXRMP_CanRegisterHostParticipantID','OXRMP_RegisterHostParticipant','actor_life_.emplace()','linked()')
close=impl[impl.index('bool HostParticipant::close()'):impl.index('HostParticipant::~HostParticipant')]
ordered(close,'close_body()','close_resources()','OXRMP_UnregisterHostParticipant','delete actor_','actor_life_->retire()','release_owner()')
assert '&a.conditions().object()!=&a' in impl and 'other->m_entity_condition==a.m_entity_condition' in impl
assert 'prior->linked()' in impl and 'OXRMP_HostParticipantsMatch(exact.data(),count)' in impl
assert 'owner_claimed_&&!owner_bank().owns_exact(this,owner_source())' in impl
ordered(patch,'bool CObjectList::OXRMP_HostParticipantsMatch','std::lock_guard<std::mutex>','OXRMP_ExactHostParticipant(expected[n])',
        'expected[i]==expected[n]','row.id.load()','row.ptr.load()','expected[n]==ptr&&expected[n]->ID()==id','if(!found)return false','id<0xffff','map_NETID[id].protected_value()','if(!found)return false','actual==count')
ordered(resources,'model_Create(name.c_str())','foreign_visual(visual)','struct Guard','k->Callback(nullptr,nullptr)')
assert 'foreign_visual(r.retained_jacket_skin->model)' in resources and 'other->retained_jacket_skin&&form_conflict' in resources
assert 'body==m->PHCharacter()' in resources and 'r.location==other->location' in resources
# Independence must be checked before native mutation, not after animation
# callbacks or AI/CForm refresh have already touched a foreign resource.
refresh=resources.split('bool HostParticipant::refresh_resources()',1)[1]
ordered(refresh,'resource_owners_distinct()','refresh_host_resource_position','r.location->level_vertex','CalculateBones_Invalidate')
active=read('adapters/openxray16/native_host_body_owner.inc')
observe=active.split('HostParticipant::observe_body(',1)[1].split('HostParticipant::private_weapon_accuracy(',1)[0]
ordered(observe,'resource_owners_distinct()','oxrmp_read_host_participant_body','r.animation.apply','refresh_resources()')
assert 'active_body_intact()||!resource_owners_distinct()||!level->bReady' in active
# Verify real stock renderer instances are removed from pool or duplicated.
pool=(engine/'src/Layers/xrRender/ModelPool.cpp').read_text(encoding='utf-8-sig')
ordered(pool[pool.index('dxRender_Visual* CModelPool::Instance_Duplicate'):],'Instance_Create(V->Type)','N->Copy(V)','N->Spawn()','return N;')
ordered(pool[pool.index('dxRender_Visual* CModelPool::Create('):],'Pool.find(low_name)','Pool.erase(it)','return Model;','Instance_Duplicate(Base)','Registry.emplace(Model','return Model;')
assert 'managed_hooks_&&allow_managed' in read('adapters/openxray16/native_guest_registry.hpp')
assert 'managed_admission_ready(h,lease,binding,*request)' in (Path(__file__).resolve().parents[1]/'adapters/openxray16/native_guest_registry.hpp').read_text()
print('HOST_PARTICIPANT_PER_OWNER_SOURCE_OK')
