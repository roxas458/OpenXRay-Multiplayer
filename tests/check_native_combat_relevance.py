"""Read-only source regression: exact local combat census ranked per native recipient."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
codec=(r/'core/include/oxrmp/native_combat.hpp').read_text()
legacy=(r/'core/include/oxrmp/visual_overlay.hpp').read_text()
core=(r/'net/src/native_combat_impl.inc').read_text()
publish=(r/'net/src/npc_scene_endpoint.inc').read_text()
scan=(r/'adapters/openxray16/campaign_native.hpp').read_text()
assert 'max_source_rows=max_campaign_agents+1' in legacy and 'max_rows=16' in legacy
assert 'max_rows=12' in codec and 'recipient_rows(' in codec
assert '16000.*16000.' in codec and 'row.key()' in codec
assert 'p_->native_combat_world_rows=std::move(combat)' in publish
assert 'rows.size()>visual_overlay::max_source_rows' in publish
assert 'ranked_prefix(rows,visual_overlay::max_rows,' in publish and 'observed_actions.resize(visual_overlay::max_rows)' not in scan
assert 'for(const auto& row:native_combat_world_rows)' in core and 'nc::recipient_rows(std::move(rows),actor.identity->body.position)' in core
assert core.index('now-stage.considered<std::chrono::milliseconds(80)')<core.index('for(const auto& row:native_combat_world_rows)')
assert 'native_combat_world_rows.clear()' in (r/'net/src/dropin_impl.inc').read_text()
fixture=(r/'tests/native_combat_enet.cpp').read_text()
assert 'nearest actual combat despite dense far census' in fixture and 'old fixed-budget projection' in fixture
print('NATIVE_COMBAT_RELEVANCE_SOURCE_OK full verified local census, bounded current own-body interest, unchanged legacy wire budget')
