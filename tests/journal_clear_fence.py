"""Source-level guard: the native UI/owner-frame clear must revoke journal
freshness before discarding the only dirty event hint. The real portable
bridge test dropin_canonical_journal_order covers the retained HUD book and
Free Play no-op of that invalidation operation.
"""
from pathlib import Path
import re

root = Path(__file__).resolve().parents[1]

def function_body(path, signature):
    source = (root / path).read_text(encoding="utf-8-sig")
    start = source.index("{", source.index(signature) + len(signature))
    depth = 1
    for end in range(start + 1, len(source)):
        depth += (source[end] == "{") - (source[end] == "}")
        if depth == 0:
            return re.sub(r"\s+", "", source[start + 1:end])
    raise AssertionError(f"Unterminated function: {signature}")

clear = function_body("adapters/openxray16/journal_runtime.hpp", "inline void clear()")
revoke = "native::invalidate_journal_observation();"
hint = "stock_quest::events::owner().clear();"
assert revoke in clear, "UI/owner-frame clear abandons dirty hint without revoking Shared Campaign journal freshness"
assert hint in clear and clear.index(revoke) < clear.index(hint), "Journal freshness must be revoked BEFORE the dirty hint is erased"

# Catching a UI failure must enter this same clear path. Do not silently drop
# the dirty event and continue offering a supposedly current observer journal.
runtime = (root / "adapters/openxray16/runtime_impl.hpp").read_text(encoding="utf-8-sig")
assert re.search(r"try\s*\{\s*journal_runtime::update\(\);\s*\}\s*catch\s*\(\.\.\.\)\s*\{\s*journal_runtime::clear\(\);", runtime)

# The callback is host/Shared only, and its endpoint operation does not clear
# the actual last complete journal edition (view/demo behavior is tested with ENet).
bridge = function_body("adapters/openxray16/bridge.cpp", "void invalidate_journal_observation() noexcept")
assert bridge == "if(endpoint&&is_host()&&shared_campaign())endpoint->invalidate_journal_observation();"
endpoint = function_body("net/src/endpoint.cpp", "void Endpoint::invalidate_journal_observation() noexcept")
assert endpoint == "if(p_->server&&party_profile::is_campaign(p_->profile)){p_->journal_observed={};p_->native_quest_marker_source={};}"
# The managed/late Viewer must consume the exact same live canonical edition
# as the old summary, never reconstruct native tasks or expose an expired book.
observer=(root/"adapters/openxray16/observer_journal_display.hpp").read_text(encoding="utf-8-sig")
page=(root/"adapters/openxray16/observer_journal_view.hpp").read_text(encoding="utf-8-sig")
viewer=(root/"adapters/openxray16/static_surface_native.inc").read_text()
assert observer.index("peer.dropin_journal_view(verified)")<observer.index("paged_.update(next)")
assert "if(!live(next))next.reset()" in page and "model_.update(JournalBook{})" in page
assert "row->description" in page and "source_->" not in page
assert all(x not in observer for x in ("GameTaskManager(", "SetTaskState(", "GiveGameTaskToActor("))
keys=viewer[viewer.index("void IR_OnKeyboardPress(int key)override"):viewer.index("void IR_OnKeyboardRelease(int key)override")]
release=viewer[viewer.index("void IR_OnKeyboardRelease(int key)override"):viewer.index("void IR_OnMouseMove(int x,int y)override")]
assert "if(!closing_)keyboard(key,false)" in release and "journal_.visible()" not in release, "journal must accept release-only edges to clear held inventory actions without replay"
assert keys.index("journal_press(key)")<keys.index("SDL_SCANCODE_ESCAPE")<keys.index("keyboard(key,true)")
focus=viewer[viewer.index("void journal_focus("):viewer.index("bool journal_press(")]
assert all(x in focus for x in ("input_.focus(!shown)", "actions_.lose_focus()", "managed_input_.focus(control_&&!shown)", "managed_actions_.focus(control_&&!shown)", "dialogue_.blur()"))
assert "if(managed_receipt&&!dialogue_.active()&&!journal_.visible()&&!sleep_active())" in viewer
assert "managed_input_.suspend(dialogue_.active()||journal_.visible()||sleep_active())" in viewer
assert "if(journal_.visible())return phase;" in viewer
assert "dialogue_.active()||journal_.visible()" in viewer
assert "if(journal_.visible()){journal_.draw();UI().RenderFont();return;}" in viewer
print("JOURNAL_CLEAR_FENCE_OK clear revokes witness and full Viewer journal clears stale book, blocks gameplay input")
