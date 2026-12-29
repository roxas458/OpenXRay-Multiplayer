"""Pinned native AI scheduling, with stock pacing fallback. No build or gameplay."""
from pathlib import Path
import math
import sys
r=Path(__file__).resolve().parents[1]
pin=Path(sys.argv[1]) if len(sys.argv)>1 else r/'engines/openxray16'
sys.path.insert(0,str(r/'tools'))
import patch_managed_ai_attention as attention
import patch_managed_mutant_condition as mutant

def ordered(s,*seq):
    i=0
    for part in seq:i=s.index(part,i)+len(part)
def read(p):return p.read_text(encoding="utf-8-sig")
def lines(b):return b.decode('utf-8-sig').replace('\r\n','\n')
game=pin/'src/xrGame'
engine=pin/'src/xrEngine'
a=attention.edits(pin,{})
m=mutant.edits(pin,a)
assert 'float shedule_Scale() const override;' in lines(m[game/'CustomMonster.h'])
cpp=lines(m[game/'CustomMonster.cpp'])
ordered(cpp,'#include "managed_ai_attention_hooks.hpp"', 'float CCustomMonster::shedule_Scale() const',
        'schedule_scale(*this,inherited::shedule_Scale())','void CCustomMonster::shedule_Update(u32 DT)',
        'Exec_Visibility();','memory().update(dt);','inherited::shedule_Update(DT);',
        'if (GetScriptControl())','ProcessScripts();','Think();','Exec_Action(dt)')
# Fast-rate stock sniper branch and the engine's frame budget/priority queue
# must be used unchanged; a close NPC is not given an out-of-band Think().
sniper=lines(a[game/'ai/stalker/ai_stalker.cpp'])
ordered(sniper,'float CAI_Stalker::shedule_Scale() const','if (!sniper_update_rate())','return (inherited::shedule_Scale());','return (0.f);')
assert 'Device.vCameraPosition.distance_to(Position()) / 200.f' in read(game/'GameObject.h')
ordered(read(engine/'xrSheduler.cpp'),'dwMin = _max(u32(30), schedulerData.t_min)','dwMax = (1000 + schedulerData.t_max) / 2',
        'scale = item.Object->shedule_Scale();','dwMin + iFloor(float(dwMax - dwMin) * scale)','clamp(dwUpdate','item.Object->shedule_Update(','dwTime + dwUpdate')
impl=read(r/'adapters/openxray16/managed_ai_attention_native.hpp').split('float schedule_scale(',1)[1].split('void clear()',1)[0]
ordered(impl,'availability_owner_view','if(!view||!std::isfinite(stock)||stock<=0.f)return stock','view->availability_generation!=generation','!view->fresh',
        '!npc.Local()','!npc.g_Alive()','!npc.getReady()','npc.getDestroy()','!npc.is_spawned()',
        'n<view->count','distance_to(view->positions[n])/200.f','value<best','best>=stock||best>=1.f||!allowed_world()',
        'HostAgentSource::bind(*g_actor)','view->scope==managed_alife_proximity::scope(source->sim)','net_Find(npc.ID())',
        'live!=&npc','source->sim.objects().object(npc.ID(),true)','!row->m_bALifeControl','!row->m_bOnline',
        'source->host.ID_to_entity(npc.ID())!=row','creature(*row)','!source->birth','availability_era().load','view->fresh','return best')
assert all(v not in impl for v in ('shedule_Update(', 'Think(', 'switch_online(', 'Send(', 'new ', 'spawn('))
frame=read(r/'adapters/openxray16/managed_alife_proximity.hpp')
ordered(frame,'inline thread_local std::shared_ptr<const Frame> owner_view,availability_owner_view','compare_exchange_weak',
        'clear_complete()','owner_view.reset()','publication().store({})','clear_availability()','availability_owner_view.reset()',
        'availability_publication().store({})','frame_positions','_valid(frame.positions[i])','void publish_availability',
        'frame.era=0','availability_generation=availability_era().load','std::make_shared<const Frame>',
        'availability_publication().store(image);availability_owner_view=std::move(image);')
# Independent reference cases at the original 200m distance scaling, stock
# interval clamping and source validity gates; no simulated network claims.
def interval(host,party,valid=True,sniper=False,low=50,high=700):
    distances=[host,*party] if valid else [host]
    scale=0 if sniper else min(distances)/200
    return max(low,min(high,low+math.floor((high-low)*scale)))
assert interval(400,[350,250,10])==82 and interval(400,[10,350,250])==82
assert interval(5,[100])==interval(5,[]) and interval(400,[10],False)==700
assert interval(400,[200])==interval(400,[]) and interval(400,[20],sniper=True)==50
print("MANAGED_NPC_SCHEDULE_SOURCE_OK pinned native scheduler, stock sniper override, verified same-map living host NPC, nearest of three, revocation and solo fallback")
