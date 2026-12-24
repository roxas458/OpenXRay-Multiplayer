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
assert endpoint == "if(p_->server&&party_profile::is_campaign(p_->profile))p_->journal_observed={};"
print("JOURNAL_CLEAR_FENCE_OK clear revokes witness before dirty hint; no other display or Free Play effects")
