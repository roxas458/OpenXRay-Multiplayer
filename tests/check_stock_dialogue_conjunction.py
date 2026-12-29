#!/usr/bin/env python3
"""Pinned original AND semantics and all-read proof for typed native dialog lists."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
stock=(engine/'src/xrGame/PhraseScript.cpp').read_text()
assert stock.count('for (const auto& precondition : Preconditions())')==2
assert stock.count('if (!predicate_result)')>=2
assert 'LoadSequence(uiXml, phrase_node, "precondition", m_Preconditions);' in stock
md=(root/'adapters/openxray16/typed_stock_metadata.hpp').read_text()
assert 'pre->size()>stock_dialogue::condition_limit' in md, 'multiple original conditions still rejected by the source parser'
assert 'p->size()>stock_dialogue::condition_limit' in md
assert 'std::move(*pre)' in md and 'std::move(*p)' in md
assert '*p==pre' in md  # exact ordered loaded metadata, no set comparison
model=(root/'adapters/openxray16/stock_dialogue_graph.hpp').read_text()
assert 'condition_limit=8' in model
assert 'std::vector<std::string> conditions' in model
assert 'using PredicateReads=std::vector<PredicateRead>' in model
assert 'callback_conjunction(' in model
assert 'for(const auto& callback:callbacks)' in model
assert 'if(!pass||shape.empty()||shape.size()>128)return {};' in model
assert 'captured.push_back({std::move(shape),*pass})' in model
assert 'if(!*pass)allowed=false;' in model
assert 'identities=std::move(captured)' in model
assert 'rows.size()!=expected->second' in model
assert 'a.reviewed!=b.reviewed' in model
native=(root/'adapters/openxray16/typed_stock_native.inc').read_text()
section=native[native.index('std::optional<bool> graph_predicate('):native.index('std::optional<GraphInspection> inspect_graph(')]
assert 'sd::callback_conjunction(callbacks,allowed,identities' in section
assert 'stock_script_shape::review(GEnv.ScriptEngine->lua(),callback' in section
assert 'verified_money_at_least(stamped,wallet' in section
assert 'sd::info_predicate(known,reads,source.id,source.expects_present())' in section
assert 'return member->count(*checked->required)!=0;' in section
inquiry=native.split('if(const auto* inquiry=stock_quest_inquiry::find(name.c_str()))',1)[1].split('if(name=="dm_universal_dialog"',1)[0]
assert inquiry.count('graph_predicate(*known,')==1
assert 'graph_predicate(*known,flags,node.have,node.lacks,callbacks' in inquiry
assert 'if(!sd::shared_world_condition_name(callback))return {}' in inquiry
assert 'const auto test=permit(*reply);if(!test){safe=false;break;}' in inquiry
assert 'if(sd::info_effect(*reply)||!reply->action.empty()||!reply->next.empty())' in inquiry
assert 'continue; // never generic-execute any original inquiry action' in inquiry
assert native.count('graph_predicate(*known,')-inquiry.count('graph_predicate(*known,')==4
assert 'if(f.inquiry)return stock_inquiry_frame(f)' in model
assert 'stock_registry_world::matches(world,cb,read.shape,read.passed,flag)' in model

assert 'frame.graph.conditions,member,*gb,wallet' in native and 'n.conditions,member,*gb,wallet' in native
assert 'graph->conditions,member,before.bags.guest,wallet' in native and 'n.conditions,member,before.bags.guest,wallet' in native
assert 'reviewed!=p.visit.reviewed' in native
print('STOCK_DIALOGUE_CONJUNCTION_SOURCE_OK exact original order, every actual typed read, masked stale/unknown rejection')
