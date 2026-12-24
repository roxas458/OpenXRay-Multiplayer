#!/usr/bin/env python3
"""Pinned private friend boundary and no callback/packet replay in typed move."""
import argparse,pathlib,subprocess,sys,tempfile
ROOT=pathlib.Path(__file__).resolve().parents[1]
PIN='e973013044fd9afcfa4eb214a811988d14b71a0d'
sys.path.insert(0,str(ROOT/'tools'))
from patch_native_ruck_transfer import edits

def main():
    p=argparse.ArgumentParser();p.add_argument('--engine',type=pathlib.Path,required=True);a=p.parse_args()
    assert subprocess.check_output(['git','-C',str(a.engine),'rev-parse','HEAD'],text=True).strip()==PIN
    with tempfile.TemporaryDirectory() as d:
        engine=pathlib.Path(d);root=engine/'src/xrGame';root.mkdir(parents=True)
        prior={}
        for n in ('GameObject.h','Inventory.h','attachment_owner.h'):
            path=root/n;stock=subprocess.check_output(['git','-C',str(a.engine),'show',PIN+':src/xrGame/'+n]);path.write_bytes(stock);prior[path]=stock+b'\n// prior source overlay\n'
        changed=edits(engine,prior);assert set(changed)==set(prior)
        for file in changed:
            data=changed[file];assert data.count(b'friend class oxrmp::native_item_move::RuckTransfer;')==1 and data.endswith(b'// prior source overlay\n')
            assert data.replace(b'    friend class oxrmp::native_item_move::RuckTransfer;\n',b'',1).replace(b'namespace oxrmp::native_item_move { class RuckTransfer; }\n',b'',1)==prior[file]
    actual=(ROOT/'adapters/openxray16/native_ruck_transfer_runtime.inc').read_text();fields=(ROOT/'adapters/openxray16/native_ruck_transfer.hpp').read_text()
    for gate in ('typeid(*t->med_)!=typeid(CMedkit)','native_owner(false)','m_pInventory','t->object_->Parent','t->e_->ID_Parent','t->e_->owner','fields_->commit()','fields_->rollback()','live_inventory::native::sample','group(store','Status::host_committed','replicas.stage','replicas.idle()','p_->fence()'):
        assert gate in actual,gate
    for forbidden in ('u_EventSend(','Process_event_ownership(','PerformMigration(','inventory().Take(','inventory().DropItem(','CallScript','Spawn_Write('):assert forbidden not in actual,forbidden
    assert 'noexcept(std::declval<BagVector&>().swap' in fields and 'noexcept(std::declval<ChildVector&>().swap' in fields
    assert 'swap_fields(true)' in fields and 'swap_fields(false)' in fields and 'unsupported_physics' in fields
    for f in (ROOT/'adapters/openxray16').glob('*'):
        if f.is_file() and f.name!='native_ruck_transfer_runtime.inc':assert b'native_item_move::native::Pair::restore(' not in f.read_bytes(),f
    print('NATIVE_RUCK_TRANSFER_SOURCE_OK private bounded friend, no raw event/callback, exact host fields and pending replica fence, no active installer')
if __name__=='__main__':main()
