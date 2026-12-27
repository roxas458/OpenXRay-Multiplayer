#!/usr/bin/env python3
"""Read-only regression for the independent protected native info owner."""
from pathlib import Path
import argparse
root=Path(__file__).resolve().parents[1]
arg=argparse.ArgumentParser();arg.add_argument('--engine',type=Path,default=root/'engines/openxray16');engine=arg.parse_args().engine
def read(path):return (root/path).read_text(encoding='utf-8-sig')
def stock(path):return (engine/'src/xrGame'/path).read_text(encoding='utf-8-sig')
def ordered(s,*tokens):
    i=0
    for token in tokens:i=s.index(token,i)+len(token)
# Original wrappers key stock global ALife by transient ID. The private
# detached native lane never invokes or alters those ordinary methods.
ordered(stock('InventoryOwner.cpp'),'m_known_info_registry(xr_new<CInfoPortionWrapper>())','xr_delete(m_known_info_registry)','m_known_info_registry->registry().init(E->ID)')
ordered(stock('alife_registry_wrapper.h'),'holder_id = 0xffff','void init(u16 id)','local_registry','objects_ptr(u16 id)','ai().get_alife()','ai().alife().registry((_registry_type*)NULL).object(id, true)')
ordered(stock('inventory_owner_info.cpp'),'bool CInventoryOwner::OnReceiveInfo','registry().objects()','known_info.emplace_back(info_id, Level().GetGameTime())','RunScriptActions','void CInventoryOwner::TransferInfo','u_EventSend','bool CInventoryOwner::HasInfo','registry().objects_ptr()')
patch=read('tools/patch_host_participant.py')
ordered(patch,'OXRMP_UnboundRegistry() const noexcept','holder_id==u16(-1)&&local_registry.empty()',
        'class CInfoPortionWrapper','friend class oxrmp::native_guest::HostParticipant','const CActor* oxrmp_survival_owner',
        'u16 oxrmp_survival_id','KNOWN_INFO_VECTOR oxrmp_survival_infos')
info=(engine/'src/xrServerEntities/InfoPortionDefs.h').read_text(encoding='utf-8-sig')
ordered(info,'struct INFO_DATA','INFO_DATA(shared_str id, ALife::_TIME_ID time)','receive_time(time)','shared_str info_id','ALife::_TIME_ID receive_time','using KNOWN_INFO_VECTOR = xr_vector<INFO_DATA>')
native=read('adapters/openxray16/managed_survival_native.inc')
ordered(native,'HostParticipant::capture_survival_info','thread_!=std::this_thread::get_id()','actor_==g_actor',
        'body_native_exact(actual)','actor_->m_known_info_registry==g_actor->m_known_info_registry',
        'registry().OXRMP_UnboundRegistry()','registry(static_cast<CInfoPortionRegistry*>(nullptr)).object(identity_.id,true)',
        'if(!wrapper->oxrmp_survival_owner)','std::in_place,std::nullopt','wrapper->oxrmp_survival_owner!=actor_',
        'rows.size()>2','row.receive_time>now','actor_marked_by_zone_3_times','snapshot.marked=row.receive_time',
        'anabiotic_in_process','snapshot.anabiotic=row.receive_time','si::valid(snapshot)','std::in_place,snapshot',
        'HostParticipant::bind_survival_info','before->has_value()','fresh&&saved','if(!fresh&&!saved)return true',
        '!si::checkpointable(saved)','expected.marked>now','expected.counter&&!code','KNOW'+'N_INFO_VECTOR staged','staged.emplace_back(shared_str("actor_marked_by_zone_3_times")',
        'survival_pstor_=std::move(pstor)','oxrmp_survival_infos.swap(staged)',
        'oxrmp_survival_owner=actor_','capture_survival_info(step)','**readback!=expected','reset_survival_info()',
        'HostParticipant::reset_survival_info','oxrmp_survival_infos.clear()','oxrmp_survival_owner=nullptr')
assert not any(x in native for x in ('TransferInfo(', 'OnReceiveInfo(', 'RunScriptActions(', 'registry().init(', 'registry().objects(', '->Die(', '->Hit('))
assert 'managed_survival_native.inc' in read('adapters/openxray16/native_host_participant.inc') and 'managed_survival_native.inc' in read('tools/patch_openxray.py')
# Persistence and native readback: no knowledge downgrade on rebind,
# no migration of an earlier owner. Original final-wave fault still stands.
codec=read('core/include/oxrmp/personal_profile.hpp')
ordered(codec,'std::optional<managed_survival::Snapshot> survival','a.survival==b.survival','retains_survival_knowledge',
        '!before.survival','before.survival->counter','retains_metabolism_knowledge','retains_survival_knowledge(before,after)',
        's.survival&&(!s.psy_health_bits','survival_bytes=1+8+8+4','r.state.survival?8:jacket_wear?7',
        'r.state.survival?7:jacket_wear?','if(r.state.survival)','actual.marked.value_or(0)','actual.anabiotic.value_or(0)',
        'actual.counter.value_or(0)','b[4]!=8','b[4]==8&&b[7]!=7','const bool survival_version=b[4]==8',
        'base_size+=survival_bytes','if(survival_version)','mask>7','actual.marked=marked','actual.anabiotic=anabiotic',
        'actual.counter=static_cast','r.state.survival=actual','pos!=b.size()-4')
frame=read('adapters/openxray16/native_guest_managed_frame.inc')
ordered(frame,'profile_survival(Row& r)','role_life.mark().alive()','body_native_exact(step)','capture_survival_info(step)',
        'actual->has_value()!=r.managed->survival_known','bind_profile_wounds','bind_survival_info(step,seed.survival,m.wound_fresh)',
        'survival->has_value()!=(seed.survival.has_value()||m.wound_fresh)','expected.survival=*survival',
        'bind_survival_capture','profile_survival(*row)','*readback==expected','checkpoint_wounds','profile_survival(r)','survival_known==survival->has_value()',
        'retire_ruck(r)','m.role_life.retire()','r.participant->close()')
ruck=read('adapters/openxray16/managed_stock_ruck.hpp')
ordered(ruck,'SurvivalCapture survival_capture_','bind_survival_capture','!psy_capture_','capture(const Exact& actual)',
        'survival_capture_()','s.survival=*survival','managed_checkpoint_state(s)')
assert 'inventory_source.survival.reset()' in read('adapters/openxray16/managed_ruck_registry.inc')
assert 'reset_survival_info()' in read('adapters/openxray16/native_host_body_owner.inc')
assert 'a.survival==b.survival' in read('adapters/openxray16/typed_stock_quest.hpp')
assert 'next.survival=profile->state.survival' in read('core/include/oxrmp/personal_apply.hpp')
assert 'unresolved_final_survival(' in read('adapters/openxray16/managed_shelter_native.hpp')
# V8 Lua knowledge is validated against the original per-body provider;
# legacy absence, including a V8 owner with only info flags, remains unknown.
policy=read('adapters/openxray16/pending_inventory_activation.hpp')
assert '(state.survival&&state.survival->counter)' not in policy
assert '!managed_survival::checkpointable(state.survival)' in policy
assert 'staged.emplace_back(shared_str("anabiotic_in_process")' not in native
assert 'return !s||!s->anabiotic;' in read('core/include/oxrmp/managed_survival.hpp')
ordered(policy,'class FirstEnrollment final','friend class oxrmp::managed_supply::Handoff','take_survival_confirmation(', 'std::exchange(confirmed_,false)', 'bool consume(', 'confirmed_=resident_inventory::same_checkpoint(')
handoff=read('adapters/openxray16/managed_supply_checkpoint.hpp')
ordered(handoff,'survival_expected_','std::optional<personal::State> acquire(', 'survival_expected_=next.survival','expect_first_survival(', 'captured_', 'prebody==durable.member.state','receipt.take_survival_confirmation(', 'survival_expected_.emplace()', 'bool retire(', 'audited.survival!=survival_expected_', 'snapshot_live(', 'audited.survival!=survival_expected_')
pending=read('adapters/openxray16/pending_inventory_native.inc')
confirm=pending[pending.index('bool confirm_first('):pending.index('bool bind_view(')]
ordered(confirm,'custody_.snapshot_live(', 'party_rollback::managed_first_enrolled(', 'custody_.expect_first_survival(')
route=read('adapters/openxray16/personal_route_carry.hpp')
assert 'y.state.survival&&x.state.survival!=y.state.survival' in route
assert '!managed_survival::checkpointable(x.state.survival)||!managed_survival::checkpointable(y.state.survival)' in route
fixture=read('tests/personal_wounds.cpp')
assert all(x in fixture for x in ('v8[4]==8&&v8[7]==7','!p::decode(*a,v6)->state.survival',
       '!p::retains_survival_knowledge(survival,psyche)','jacket_v8[4]==8','bad_v8[survival_at+1]=1',
       'store.update(*a,5,psyche).status==p::Status::conflict','!detached_info.retire(info_owner.mark(),psyche)'))
print('MANAGED_SURVIVAL_INFO_SOURCE_OK actual detached native INFO_DATA owner, exact V8 durable presence/timestamps, legacy unknown and private original Lua counter or true legacy unknown; no personal flag award or final death')
