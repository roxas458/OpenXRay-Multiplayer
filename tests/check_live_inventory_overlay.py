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
    names=('Inventory.cpp','InventoryOwner.cpp','xrServer_process_event.cpp','Actor_Events.cpp','xrServer_process_event_ownership.cpp','xrServer_process_event_reject.cpp','attachment_owner.h')
    stocks={n:subprocess.check_output(['git','-C',str(a.engine),'show',PIN+':src/xrGame/'+n]) for n in names}
    for nl in (b'\n',b'\r\n'):
        with tempfile.TemporaryDirectory() as d:
            engine=pathlib.Path(d);root=engine/'src/xrGame';root.mkdir(parents=True)
            prior={};expected={}
            for n,raw in stocks.items():
                file=root/n
                stock=raw.replace(b'\r\n',b'\n').replace(b'\n',nl)
                if n=='Inventory.cpp':
                    # No earlier overlay: must read the actual stock file.
                    file.write_bytes(stock)
                    expected[file]=stock
                else:
                    # An earlier composer may supply bytes without a backing
                    # file. The patch must not even try to reopen such a path.
                    prior[file]=expected[file]=stock+nl+b'// prior source overlay'+nl
            changed=edits(engine,prior)
            assert set(changed)==set(expected)
            for file,original in expected.items():
                patched=changed[file]
                if file.name=='attachment_owner.h':
                    declaration=b'    virtual bool can_attach(const CInventoryItem* inventory_item) const;'
                    query=b'    bool OXRMP_StockMayAttach(const shared_str& section) const { for (const auto& candidate : m_attach_item_sections) if (candidate == section) return true; return false; }'
                    assert patched==original.replace(declaration,declaration+nl+query,1)
                    assert patched.count(query)==1
                    continue
                note=b'    oxrmp::live_inventory::Events::note();'+nl
                include=b'#include "live_inventory_events.hpp"'+nl
                assert patched.count(note)==patched.count(include)==1
                assert patched.index(note)>patched.index(include)
                stripped=patched.replace(note,b'',1).replace(include,b'',1)
                if file.name=='InventoryOwner.cpp':
                    take=b'    object->callback(GameObject::eOnItemTake)(inventory_item->object().lua_game_object());'
                    hook=b'    oxrmp::ground_native::stock_host_credit_take_'
                    args=b'(*object,*inventory_item);'
                    wrapped=hook+b'before'+args+nl+take+nl+hook+b'after'+args
                    ground=b'#include "ground_loot_hooks.hpp"'+nl
                    assert stripped.count(wrapped)==stripped.count(ground)==1
                    stripped=stripped.replace(wrapped,take,1).replace(ground,b'',1)
                assert stripped==original,file.name
    actual=(ROOT/'adapters/openxray16/live_inventory_native.inc').read_text(encoding='utf-8-sig')
    for gate in ('e.ID_Parent!=actor.ID','e.owner!=actor.owner','sim.objects().object(e.ID,true)','e.m_bALifeControl','ids!=server_children','ids!=local_children','guest_story::native::verified_scope','Events::Watch','load_single','captured_single','inspect_bag','owner->get_money()!=companion->m_dwMoney','audited->money=owner->get_money()'):
        assert gate in actual,gate
    for forbidden in ('u_EventSend','PerformMigration(','inventory().Take(','inventory().DropItem(','Spawn_Write','seal_checkpoint('):assert forbidden not in actual,forbidden
    migration=subprocess.check_output(['git','-C',str(a.engine),'show',PIN+':src/xrGame/xrServer_perform_migration.cpp']).decode()
    assert migration[migration.index('{')+1:].lstrip().startswith('return;') # pinned stock owner migration is a no-op
    patch=(ROOT/'tools/patch_openxray.py').read_text(encoding='utf-8-sig');assert patch.index('ground_loot_hooks(ae,go)')<patch.index('inventory_files=live_inventory.edits')
    assert patch.index('runtime_files=guest_runtime.edits')<patch.index('inventory_files=live_inventory.edits')
    assert patch.index('inventory_files=live_inventory.edits')<patch.index('actor_events.write_bytes(ae)')
    for file in (ROOT/'adapters/openxray16').glob('*'):
        if file.is_file() and file.name!='live_inventory_native.inc':assert b'live_inventory::native::stage_checkpoint(' not in file.read_bytes(),file
    print('LIVE_INVENTORY_SOURCE_OK optional event observation, composed LF/CRLF patch order, exact native ownership, no stock migration')
if __name__=='__main__':main()
