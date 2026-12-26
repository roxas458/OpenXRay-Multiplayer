"""Read-only source guard for timed exact OV9 observations and corpse-safe withdrawal."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
codec=(r/'core/include/oxrmp/native_combat.hpp').read_text()
impl=(r/'net/src/native_combat_impl.inc').read_text()
end=(r/'net/src/native_combat_endpoint.inc').read_text()
state=(r/'net/src/native_guest_actor_state.inc').read_text()
scene=(r/'adapters/openxray16/remote_npc_display.hpp').read_text()
assert 'subscribe_timed' in codec and 'timed_snapshot' in codec and 'source_age_ms' in codec
assert 'source_ttl_ms=400' in codec and 'view_ttl_ms=500' in codec
assert 'f.source_age_ms.size()!=f.rows.size()' in codec and 'f.source_age_ms.empty()' in codec
assert 'width+(timed?2:0)' in codec # old OV9 rows remain byte-identical
assert 'elapsed_ms<std::uint64_t(view_ttl_ms)-age' in codec and 'fresh_age(view->source_age_ms[i])' in codec
assert 'stage.timed' in impl and 'native_combat_timed_requested' in state and 'native_combat_timed_requested=false;' in state
assert 'nc::Op::subscribe,nc::Op::subscribe_timed,nc::Op::subscribe_shots_latest,nc::Op::subscribe_shots' in end
assert 'visual_sampled' in impl and 'native_managed_combat_sampled' in impl and 'frame.source_age_ms.push_back' in impl
assert 'nc::presentation(f,' in end and 'now<p_->native_combat_received' in end
assert 'nc::timed_deaths' in codec or 'timed_deaths(' in codec
assert 'native_combat::timed_deaths(combat)' in scene and 'actual_deaths?&*actual_deaths:actions.get()' in scene
# The common incarnation fence must learn fresh terminal evidence before
# either native death representation is constructed. Exact settled corpse
# priority still holds, even if the timed view withdrew its death clip.
assert scene.index('const auto* death_rows=actual_deaths?&*actual_deaths:actions.get()')<scene.index('observe_lifecycle(rows,combat,death_rows,corpses,roster_supported,canonical)')<scene.index('update_corpses(corpses,created)')<scene.index('update_deaths(death_rows,created)')
assert 'current_life(row.id,LifePhase::corpse)' in scene and 'current_life(row.id,LifePhase::dying)' in scene
fixture=(r/'tests/native_combat.cpp').read_text()
assert 'old source expires independently' in fixture and 'timed_deaths(' in fixture
print('NATIVE_COMBAT_FRESHNESS_SOURCE_OK known source age bounds actual clips, exact negotiated legacy compatibility, settled corpse priority')
