"""Native solved movement updates actual stock stamina, without global actor tick."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
stock=(engine/'src/xrGame/ActorCondition.cpp').read_text(encoding='utf-8-sig')
assert 'ConditionWalk(cur_weight / base_weight, isActorAccelerated(object().mstate_real' in stock
assert 'ConditionStand(cur_weight / base_weight)' in stock
assert 'm_fPower -= power;' in stock
source=(root/'adapters/openxray16/native_guest_motion_actor.inc').read_text()
frame=(root/'adapters/openxray16/native_guest_managed_frame.inc').read_text()
condition=(root/'adapters/openxray16/managed_stamina_native.inc').read_text()
def ordered(source,*seams):
    at=0
    for seam in seams:at=source.index(seam,at)+len(seam)
ordered(source[source.index('HostController::stamina('):], 'resolve(', 'verified_managed_motion_scope(', 'recheck(*r,true)', 'stamina_clock.advance(', 'Level().GetGameTime()', 'OXRMP_ManagedStamina(')
ordered(frame,'controller.observe(', 'publish_solved_body_observation(', 'controller.stamina(', 'controller.drive(')
ordered(condition,'OXRMP_MotionConditionLoaded(', 'SetConditionDeltaTime(seconds)', 'ConditionWalk(', 'ConditionStand(', 'SetPower(GetPower())', 'SetConditionDeltaTime(0.f)')
ordered(condition,'owner->GetOutfit()','ItemFromSlot(OUTFIT_SLOT)!=outfit','outfit->object().H_Parent()!=owner',
        'section!=shared_str("novice_outfit")&&section!=shared_str("stalker_outfit")','GetPowerLoss()',
        '!oxrmp::managed_supply::private_medusa_belt_rate(owner)')
assert 'owner==g_actor' in condition and 'owner->g_Alive()' in condition
assert 'UpdateCondition(' not in '\n'.join(line.split('//',1)[0] for line in condition.splitlines())
print('managed stamina actual stock local walk/stand and exact solved/ack clock, no global condition update')
