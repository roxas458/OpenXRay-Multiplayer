"""Static regression: exact independent native motion owners, no admission expansion."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def read(rel):return(root/rel).read_text()
def ordered(s,*tokens):
    start=0
    for t in tokens:
        at=s.find(t,start)
        assert at>=0,t
        start=at+len(t)
directory='adapters/openxray16/'
portable=read(directory+'native_guest_motion.hpp')
book=portable.split('template<std::size_t Capacity>class ControllerOwners',1)[1].split('struct Intent',1)[0]
ordered(book,'std::array<std::optional<Entry>,Capacity>','mutable std::mutex','std::thread::id thread_',
    'if(!owner||!valid(source))return false','std::this_thread::get_id()','thread_!=caller',
    'row->owner==owner','a.scene!=b.scene','a.key.session!=b.key.session','a.key.world!=b.key.world',
    'a.key.peer==b.key.peer','a.key.actor==b.key.actor','a.key.client==b.key.client','a.key.lease.same(b.key.lease)',
    'a.actor==b.actor','a.movement==b.movement','a.body==b.body','a.birth==b.birth','a.role==b.role',
    'if(!available)return false','available->emplace(Entry{owner,source})')
assert 'alive()' not in book  # no expired-slot cleanup; only explicit release
ordered(book,'bool owns_exact(','thread_!=std::this_thread::get_id()||!valid(source)','same(row->source,source)',
    'bool release(','thread_!=std::this_thread::get_id()','row.reset()','for(const auto& other:rows_)if(other)return true;','thread_={}')
native=read(directory+'native_guest_motion_actor.inc')
assert 'ControllerOwners<bootstrap::max_managed_guests> active_owners' in native and 'active_owner.load()' not in native
ordered(native,'struct Resolved','source_of(const Resolved& r)','key_of(s),s.scene,r.actor,r.movement,r.body','s.managed->birth','s.managed->role',
    'owns_exact(owner,source_of(r))','HostController::~HostController()','active_owners.contains(this)','bool HostController::open',
    'resolve(ticket,witness,true)','next->input.bind(key_of(r->scope))','active_owners.claim(this,source_of(*r))',
    'used_=true;state_=std::move(next)')
for name,next_name in [('submit','drive'),('drive','observe'),('observe','stamina'),('stamina','close'),('close','retire_after_detach')]:
    block=native.split(f'HostController::{name}(',1)[1].split(f'HostController::{next_name}(',1)[0]
    ordered(block,'active_owners.owns(this)','resolve(ticket,witness','bound(this,*r)','same_owner_scope(state_->scope,r->scope)')
    if name in ('submit','drive','stamina'):
        assert 'recheck(*r,true)||!bound(this,*r)' in block
close=native.split('bool HostController::close(',1)[1].split('bool HostController::retire_after_detach()',1)[0]
ordered(close,'oxrmp_active_guest_body_stop','active_owners.release(this)','state_->input.retire()','state_.reset()')
detach=native.split('bool HostController::retire_after_detach()',1)[1]
ordered(detach,'state_->scope.actor_life.alive()','OXRMP_IsHostParticipantID','s.scene_life.alive()','active_owners.release(this)','state_.reset()')
assert read(directory+'native_guest_registry.hpp').count('managed_hooks_&&allow_managed')==1
assert 'managed_admission_ready(h,lease,binding,*request)' in (Path(__file__).resolve().parents[1]/'adapters/openxray16/native_guest_registry.hpp').read_text()
fixture=read('tests/native_guest_motion.cpp')
ordered(fixture,'m::ControllerOwners<3> owners','owners.claim(&owner1,a)','owners.claim(&owner2,b)&&owners.claim(&owner3,c)&&!owners.claim(&owner4,d)',
    'std::thread intrusive','l1.retire()','owners.release(&owner1)','owners.claim(&owner4,d)&&owners.owns_exact(&owner4,d)&&owners.owns_exact(&owner2,b)&&owners.owns_exact(&owner3,c)')
print('NATIVE_PARTY_MOTION_OWNERS_SOURCE_OK bounded independent controller lifetimes; exact actor/client/peer/body, same world, no admission expansion')
