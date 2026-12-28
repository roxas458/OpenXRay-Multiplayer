"""Read-only CoP sleep/Medusa clock checks, including original update order."""
from pathlib import Path
src=Path(__file__).resolve().parents[1]
def read(n):return (src/n).read_text()
belt=read("core/include/oxrmp/managed_medusa_belt.hpp")
assert "advance_sleep(" in belt and "sleep_window(" in belt
profile=read("core/include/oxrmp/personal_profile.hpp")
assert "long_clock?14:belt_clock?13" in profile
import struct,sys
def f(x):return struct.unpack("<f",struct.pack("<f",x))[0]
def order(s,*xs):
    cursor=0
    for x in xs:cursor=s.index(x,cursor)+len(x)
root=Path(sys.argv[1]) if len(sys.argv)>1 else src/"engines/openxray16"
actor=(root/"src/xrGame/Actor.cpp").read_text(encoding="utf-8-sig")
stock=actor.split("void CActor::UpdateArtefactsOnBeltAndOutfit()",1)[1]
order(stock,"if (update_time < ARTEFACTS_UPDATE_TIME)","update_time += conditions().fdelta_time()","return;","f_update_time = update_time","update_time = 0.0f","for (auto& it : inventory().m_belt)","conditions().ChangeRadiation((artefact->m_fRadiationRestoreSpeed * art_cond) * f_update_time)")
order(belt,"namespace detail","Tick tick{{},managed_wound::value(before.pending_bits)}","if(age<threshold)","age+seconds","else if(native_rate!=0.f)","native_rate*age","return valid(tick.next)")
order(profile,"long_clock?14:belt_clock?13","b[4]!=13&&b[4]!=14","b[4]==13||b[4]==14","!managed_medusa_belt::valid(clock)||managed_medusa_belt::long_clock(clock)!=(b[4]==14)")
native=read("adapters/openxray16/managed_sleep_condition_native.inc")
order(native,"OXRMP_CommitSleepCondition(","valid_due(medusa_due)","if(medusa_due!=0.f)ChangeRadiation(medusa_due)","UpdateRadiation()","clamp(m_fRadiation","actual->metabolism==expected.metabolism")
order(native,"HostParticipant::commit_sleep","body->same(staged.body)","*belt_clock!=staged.belt_clock","plan_medusa_tick(float(elapsed)/1000.f,staged.hours)","tick->belt!=staged.belt","*expected,armor,tick->due","commit_medusa_tick(*tick)","*readback!=tick->next","resulting_clock=tick->next")
# Independent binary32 boundary oracle (not execution of the C++ receiver).
rate=f(-.002)
for h in range(1,25):
    lo=f(3600*h);hi=f(f(lo+10)+f(.1))
    for age in (0.,f(.04),f(.09999999)):
        for drift in (0,1,4999,5000,9999,10000):
            secs=f(f(h*3600000+drift)/f(1000));carried=f(secs+age);queued=f(carried*rate)
            assert lo<=carried<=hi and f(rate*hi)<=queued<=f(rate*lo)
            assert queued<0 and max(0.,f(0.+queued))==0.
print("SLEEP_BELT_CLOCK_SOURCE_OK stock per-owner update order, checked V13/V14 restore boundary, 432 independent float32 hour/drift/age cases; no game run")
