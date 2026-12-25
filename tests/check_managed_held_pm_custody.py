"""Read-only private held-and-loaded PM source prerequisite; no shot authority."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
ruck=(root/'adapters/openxray16/managed_stock_ruck.hpp').read_text()
visit=ruck[ruck.index('using HeldPMVisit='):ruck.index('// Plan from the actual original native bag.')]
def ordered(s,*tokens):
    start=0
    for token in tokens:start=s.index(token,start)+len(token)
ordered(visit,'pending_','world_drop::journal().blocked()','world_pickup::journal().blocked()','npc_handoff::journal().blocked()','reload::journal().blocked()','capture(actual)','stock_layout()','!layout->held','dynamic_cast<const LocalPM*>','owned(*u.entity,*u.ticket,u.born.mark())','pm_exact','!row->rounds','pm->held_exact','before->items','identity_.mark()','u.born.mark()','*u.ticket','visit(*pm,*entity,birth)','!bag.alive()','!birth.alive()','stock_layout()','retained.entity.get()!=entity','retained.entity->ID!=id','retained.born.mark().same(birth)','retained.ticket->same(ticket)','owned(*retained.entity,*retained.ticket,birth)','after=capture(actual)','*after==*before')
for forbidden in ('SetAmmoElapsed(', 'set_rounds(', 'FireTrace(', 'FireBullet(', 'AddBullet(', 'u_EventGen(', 'set_hand(', 'm_magazine.pop_back('):assert forbidden not in visit,forbidden
print('MANAGED_HELD_PM_CUSTODY_SOURCE_OK actual held loaded PM / CSE / child lifetime and exact recheck; no mutation or projectile')
