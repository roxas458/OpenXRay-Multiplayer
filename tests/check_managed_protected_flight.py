"""Read-only actual stock protected flight, private source and checkpoint scope."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
sys.path.insert(0,str(root/'tools'))
import patch_managed_projectile as projectile
import patch_managed_ai_attention as attention
out=projectile.edits(engine,attention.edits(engine,{}))
body=out[engine/'src/xrGame/Level_Bullet_Manager.cpp'].decode()
header=out[engine/'src/xrGame/Level_Bullet_Manager.h'].decode()
for t in ('struct ManagedFlight','std::optional<ManagedFlight> m_oxrmp_flight','OXRMP_StageProtectedFlight','ManagedFlight* flight=nullptr','OXRMP_ManagedFlightCheckpointClear'):
    assert t in header,t
stage=body.split('CBulletManager::OXRMP_StageProtectedFlight(',1)[1].split('bool CBulletManager::OXRMP_CommitProtectedFlight(',1)[0]
assert 'guest_transaction_current(source,tx)' in stage and 'guest_flight_world(source)' in stage and 'GMLib.GetMaterialByIdx' in stage
assert stage.index('m_oxrmp_flight.emplace(actual')<stage.index('new mp::GuestFlightAdmission') and 'm_Bullets.' not in stage
commit=body.split('bool CBulletManager::OXRMP_CommitProtectedFlight(',1)[1].split('bool CBulletManager::OXRMP_CancelProtectedFlight(',1)[0]
for t in ('f.identity.mark().same(a.flight_)','f.tx.same(a.transaction_)','f.source.same(a.source_)','f.frame!=Device.dwFrame','a.settled_=true;f.active=true'):
    assert t in commit,t
cancel=body.split('bool CBulletManager::OXRMP_CancelProtectedFlight(',1)[1].split('bool CBulletManager::OXRMP_ManagedFlightCheckpointClear(',1)[0]
assert 'f.active||' in cancel and 'm_oxrmp_flight.reset()' in cancel
update=body.split('void CBulletManager::OXRMP_UpdateProtectedFlight()',1)[1].split('CBulletManager::OXRMP_ManagedDischarge(',1)[0]
assert 'guest_flight_world(f.source)' in update and 'f.age_ms>4000.f' in update and 'process_bullet(storage,f.bullet,dt,&f)' in update
branch=body.split('    if(flight)\n',1)[1].split('    else\n    {\n    bool oxrmp_hit',1)[0]
for t in ('RayQuery(storage,RD,nullptr','update_bullet(bullet,data,gravity,air_resistance)','if(hit.O)','bullet.speed=0.f','ObjectHit(&stock_hit,&bullet','FireShotmark(&visual'):
    assert t in branch,t
for t in ('RegisterEvent(', 'GE_HIT(', 'firetrace_callback(', 'm_Bullets.emplace'):
    assert t not in branch,t
assert 'trajectory_check_error(previous_position, storage, bullet, low, time, gravity, air_resistance,flight)' in body and 'try_update_bullet(' in body
# The same process high water covers initial source admission, immediate
# target impact and actual later paid-flight contact (three distinct sites).
assert body.count('const auto serial=oxrmp_next_guest_discharge_serial()')==3
assert 'm_oxrmp_flight.emplace(actual,source,tx,serial,Device.dwFrame,world,member,lease)' in stage
assert 'OXRMP_ProtectedDynamicContact(*flight,hit,data.collide_position,data.collide_time,RD)' in branch
assert branch.index('OXRMP_ProtectedDynamicContact(*flight')<branch.index('bullet.speed=0.f;',branch.index('OXRMP_ProtectedDynamicContact(*flight'))
assert 'm_BulletsRendered.push_back(m_oxrmp_flight->bullet)' in body and 'OXRMP_UpdateProtectedFlight();' in body
assert 'void CBulletManager::Clear()\n{\n    m_oxrmp_flight.reset();' in body
runtime=(root/'adapters/openxray16/native_guest_host_runtime.hpp').read_text()
assert 'managed_zone_native::checkpoint_clear()&&Level().BulletManager().OXRMP_ManagedFlightCheckpointClear()' in runtime
print('MANAGED_PROTECTED_FLIGHT_SOURCE_OK actual stock segmented flight, static material/mark, sealed later dynamic contact, private source and checkpoint scope')
