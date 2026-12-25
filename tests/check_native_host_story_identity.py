#!/usr/bin/env python3
"""Pinned native host story identity/census proof; read-only, no compiler."""
from pathlib import Path
import subprocess,sys
r=Path(__file__).resolve().parents[1]
e=Path(sys.argv[1]) if len(sys.argv)>1 else r/'engines/openxray16'
assert subprocess.check_output(['git','-C',str(e),'rev-parse','HEAD'],text=True).strip()=='e973013044fd9afcfa4eb214a811988d14b71a0d'
stock=e/'src/xrGame'
source=(r/'adapters/openxray16/host_agent_source.hpp').read_text()
assert 'ai().alife().initialized()' in source and 'sim.objects().object(obj.ID(),true)' in source
assert 'npc->m_story_id==INVALID_STORY_ID||sim.story_objects().object(npc->m_story_id,true)==npc' in source
assert 'const CALifeStoryRegistry& story_objects() const;' in (stock/'alife_simulator_base.h').read_text()
registry=(stock/'alife_story_registry.cpp').read_text();assert 'Specified story object is already in the Story registry!' in registry
assert 'm_objects.insert(std::make_pair(id, object));' in registry
inline=(stock/'alife_story_registry_inline.h').read_text();assert 'CALifeStoryRegistry::object(ALife::_STORY_ID id, bool no_assert) const' in inline and 'return (*I).second;' in inline
census=(r/'adapters/openxray16/campaign_view.hpp').read_text()
assert 'sample.story!=UINT32_MAX&&!story_ids_.insert(sample.story).second' in census
assert census.index('!story_ids_.insert(sample.story).second')<census.index('if(!full||!valid_)return false;')<census.index('owner=std::move(next);')
scan=(r/'adapters/openxray16/campaign_native.hpp').read_text();assert 'source->owns(*obj,a.kind==AgentKind::stalker)||!census.add' in scan and 'complete=census.commit(complete,s.agents,submit,publish)' in scan
print('canonical host CSE/ALife story registry identity and atomic contradictory census refusal')
