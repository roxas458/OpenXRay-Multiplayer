#!/usr/bin/env python3
"""Read-only admission/stock-source regression. Never runs the game or Lua."""
from pathlib import Path
import sys
root = Path(__file__).resolve().parents[1]
src = Path(sys.argv[1]) / 'src/xrGame'
engine = (src / 'PhraseDialog.cpp').read_text()
ui = (src / 'ui/UITalkWnd.cpp').read_text()
ph = (src / 'Phrase.cpp').read_text()
assert 'm_text.size() == 0' in ph and 'm_script_text_val.size() == 0' in ph
assert 'm_script_text_id.size() == 0' in ph and 'm_pCurrentDialog->allIsDummy()' in ui
assert 'SayPhrase(phrase->GetID())' in ui and 'if (!ph)\n        return;' in engine
assert 'add_edge(prev_phrase_id, phrase_id' in engine
model = (root / 'adapters/openxray16/stock_dialogue_graph.hpp').read_text()
hub = model[model.index('pure_hub_roles('):model.index('inline std::optional<std::map<std::string,bool>> roles(')]
for fence in ('info_effect(*n)', '!n->action.empty()', '!n->conditions.empty()', 'auto_member->next.front()!=auto_npc->id',
              'found.first->second==member', 'n.next.size()!=1||n.text.empty()', 'can_exit.size()!=g.nodes.size()',
              'id!=auto_member->id&&!acyclic(*g.get(id))', '!g.conditions.empty()'):
    assert fence in hub, fence
assert 'result.next=choices(f,*successors)' in model and 'successors=&silent_reply->next' in model
assert 'if(!current(f,now)){clear();return {};}' in model and 'if(has_silent_nodes(f.graph)&&f.graph.id!=stock_pripyat_start::evacuation&&!automatic_intro&&(!f.effects.empty()' in model
md = (root / 'adapters/openxray16/typed_stock_metadata.hpp').read_text()
assert 'p->IsDummy()!=n.text.empty()' in md and 'p->OXRMP_HasDynamicText()' in md
native = (root / 'adapters/openxray16/typed_stock_native.inc').read_text()
assert native.index('metadata::loaded_graph(actual,*graph)') < native.index('remember_passive(passive_hubs,hub_labels)')
assert '(!other_topics&&!topic)' in native and 'other_topics->size()<sd::topic_offer_limit-1' in native
assert 'if(!step->quest)return {step->next?Status::spoken:Status::closed' in native
print('STOCK_PASSIVE_CHOICE_HUB_SOURCE_OK: stock silent pair, retained original graph, real choices, no effect')
