"""Mixed ordinary stock containers: retain every unselected original row."""
from pathlib import Path
import argparse
p=argparse.ArgumentParser();p.add_argument('--engine',type=Path,required=True);a=p.parse_args()
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text()
def ordered(s,*tokens):
    at=0
    for token in tokens:
        at=s.find(token,at)
        assert at>=0,token
        at+=len(token)
A='adapters/openxray16/'
ledger=read(A+'managed_world_drop.hpp')
assert 'struct BoxChildState' in ledger,'missing retained native metadata for mixed containers'
ordered(ledger,'struct BoxChildState','std::string section','std::uint64_t class_id','graph','condition','server_condition','operator==','struct BoxChild','std::optional<BoxChildState> state','state==b.state')
ordered(ledger,'valid(const Box&','(c.kind!=personal::Kind{}&&!world_drop::box_supported(c.kind))','!c.state','c.state->section.empty()','c.state->condition>personal::max_condition_bits','!world_drop::box_supported(k.kind)')
n=read(A+'ground_loot_native.inc')
child=n[n.index('std::optional<pickup::BoxChild> box_child('):n.index('bool box_roster_after(const pickup::Key& k,')]
ordered(child,'obj.H_Parent()!=&box','obj.GetScriptBinderObject()','item->m_pInventory','server_custody','e->m_tClassID!=obj.GetClassId()','m_story_id','personal::condition_word(item->GetCondition())','personal::condition_word(e->m_fCondition)','personal::Kind kind{}','box_item(box,container,obj,*recipe)','kind=recipe->kind','return pickup::BoxChild')
# No arbitrary virtual CSE save or script callback for retained unknown rows.
assert 'e->can_save()' not in child and 'e->match_configuration()' not in child
ordered(n[n.index('bool box_roster_after(const pickup::Key& k,'):], 'box_child(box,container,*obj)','!(*actual==old)','local_roster!=expected','local_children!=expected','alife_children==expected')
ordered(n[n.index('std::optional<BoxOffer> box_offer(CActor& actor,bool'):], 'box_child(*selected,*container,*obj)','children.push_back(*child)','std::none_of(children.begin(),children.end()','world_drop::box_supported(child.kind)','return BoxOffer','begin_box_pickup(CActor&','offer->same(*prior)','row.kind==kind','box_item(*box,*container,*item,*recipe)','source.box=offer->box','source.box->remaining[source.box->remaining_count++]=child','pickup::journal().begin_box','item->DestroyObject()')
stock=(a.engine/'src/xrGame/InventoryBox.cpp').read_text(encoding='utf-8-sig')
ordered(stock,'m_items.push_back(id)','itm->H_SetParent(this)','itm->setVisible(FALSE)','itm->setEnabled(FALSE)','m_items.erase(it)','itm->H_SetParent(NULL, dont_create_shell)','if (m_in_use)')
callback=(a.engine/'src/xrGame/GameObject.cpp').read_text(encoding='utf-8-sig')
ordered(callback,'void CGameObject::net_Relcase(IGameObject* O)','scriptBinder.net_Relcase(O)')
print('REMOTE_NATIVE_MIXED_BOX_SOURCE_OK complete immutable local/CSE/ALife roster retains unknown ordinary items and only eligible supply is removed')
