"""One real selected object may be given from the host's stock grouped ruck cell."""
import sys
from pathlib import Path
r=Path(__file__).resolve().parents[1]
src=Path(sys.argv[1])/'src'/'xrGame'/'ui'
def read(p): return p.read_text(encoding="utf-8-sig")
menu=read(r/'adapters/openxray16/coop_transfer_preview.hpp')
clicked=menu.split('if(tag>=stock_transfer_tag',1)[1].split('if(tag<tag_base',1)[0]
assert 'r.stock_single!=single_cell' in clicked
assert 'item.IsQuestItem()' in clicked and 'item.object().ID()!=r.stock_local' in clicked
assert 'item.object().spawn_time()!=r.stock_spawned' in clicked and 'native::handoff_same_item(r.stock_local,r.cookie)' in clicked
assert clicked.count('host_transfer_ui::stage(')==1 and 'PopChild(' not in clicked
opening=menu.split('if(native::shared_campaign()){',1)[1].split('if(!native::handoff_enabled()',1)[0]
assert 'rows.stock_single=single_cell' in opening and 'item.IsQuestItem()' in opening
assert 'Transfer one to player' in opening and 'Передать 1 шт.' in opening
assert 'if(!native::handoff_enabled()||!single_cell)' in menu
assert 'auto c=single_cell?handoff_item::inspect(item):std::nullopt' in menu
stock=read(src/'UIActorMenu.cpp')
assert 'PIItem CUIActorMenu::CurrentIItem() { return (m_pCurrentCellItem) ? (PIItem)m_pCurrentCellItem->m_pData : NULL; }' in stock
# A change of head item can occur without a change of cell pointer.
drop=read(src/'UICellItem.cpp').split('CUICellItem* CUICellItem::PopChild(',1)[1].split('bool CUICellItem::HasChild(',1)[0]
assert 'std::swap(itm->m_pData, m_pData)' in drop
reg=read(r/'adapters/openxray16/remote_inventory_registry.inc')
assert 'obj->spawn_time()!=intent.spawned' in reg and 'begin_host_ruck_transfer' in reg
print('HOST_STACKED_GIFT_SOURCE_OK one live head item only; reselect/stale owner or lease rejected')
