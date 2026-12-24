#!/usr/bin/env python3
"""Read exact pinned source event boundaries; no mutation or admission fixture."""
import argparse,pathlib,subprocess,sys,tempfile
ROOT=pathlib.Path(__file__).resolve().parents[1]
PIN='e973013044fd9afcfa4eb214a811988d14b71a0d'
sys.path.insert(0,str(ROOT/'tools'))
from patch_live_inventory import edits

def main():
    p=argparse.ArgumentParser();p.add_argument('--engine',type=pathlib.Path,required=True);a=p.parse_args()
    assert subprocess.check_output(['git','-C',str(a.engine),'rev-parse','HEAD'],text=True).strip()==PIN
    names=('Inventory.cpp','InventoryOwner.cpp','xrServer_process_event.cpp','Actor_Events.cpp','xrServer_process_event_ownership.cpp','xrServer_process_event_reject.cpp')
    with tempfile.TemporaryDirectory() as d:
        engine=pathlib.Path(d);root=engine/'src/xrGame';root.mkdir(parents=True)
        prior={}
        for n in names:
            file=root/n;stock=subprocess.check_output(['git','-C',str(a.engine),'show',PIN+':src/xrGame/'+n]);file.write_bytes(stock)
            # Synthetic preceding patch image marker: the inventory overlay
            # must modify composed source bytes, not replay original files.
            prior[file]=stock+b'\n// prior source overlay\n'
        changed=edits(engine,prior);assert set(changed)==set(prior)
        for file in changed:
            patched=changed[file];assert patched.count(b'Events::note();')==1 and patched.count(b'live_inventory_events.hpp')==1
            assert patched.endswith(b'// prior source overlay\n')
            assert patched.index(b'Events::note();')>patched.index(b'#include "live_inventory_events.hpp"')
            assert patched.replace(b'    oxrmp::live_inventory::Events::note();\n',b'',1).replace(b'#include "live_inventory_events.hpp"\n',b'',1)==prior[file]
    actual=(ROOT/'adapters/openxray16/live_inventory_native.inc').read_text()
    for gate in ('e.ID_Parent!=actor.ID','e.owner!=actor.owner','sim.objects().object(e.ID,true)','e.m_bALifeControl','ids!=server_children','ids!=local_children','guest_story::native::verified_scope','Events::Watch','load_single','captured_single','inspect_bag','owner->get_money()!=companion->m_dwMoney','audited->money=owner->get_money()'):
        assert gate in actual,gate
    for forbidden in ('u_EventSend','PerformMigration(','inventory().Take(','inventory().DropItem(','Spawn_Write','seal_checkpoint('):assert forbidden not in actual,forbidden
    migration=subprocess.check_output(['git','-C',str(a.engine),'show',PIN+':src/xrGame/xrServer_perform_migration.cpp']).decode()
    assert migration[migration.index('{')+1:].lstrip().startswith('return;') # pinned stock owner migration is a no-op
    patch=(ROOT/'tools/patch_openxray.py').read_text();assert patch.index('ground_loot_hooks(ae,go)')<patch.index('inventory_files=live_inventory.edits')
    assert patch.index('runtime_files=guest_runtime.edits')<patch.index('inventory_files=live_inventory.edits')
    assert patch.index('inventory_files=live_inventory.edits')<patch.index('actor_events.write_bytes(ae)')
    for file in (ROOT/'adapters/openxray16').glob('*'):
        if file.is_file() and file.name!='live_inventory_native.inc':assert b'live_inventory::native::stage_checkpoint(' not in file.read_bytes(),file
    print('LIVE_INVENTORY_SOURCE_OK optional event observation, composed patch order, exact native ownership, no stock migration/admission caller')
if __name__=='__main__':main()
