#!/usr/bin/env python3
"""Read-only contract for managed topic admission. Does not compile or launch."""
from pathlib import Path
from itertools import product

repo = Path(__file__).resolve().parents[1]
src = repo / "adapters/openxray16"
model = (src / "stock_dialogue_graph.hpp").read_text()
native = (src / "typed_stock_native.inc").read_text()
session = model.split("std::optional<Offer> begin_topics(", 1)[1].split("// A continuation", 1)[0]
assert "frames.size()>topic_source_limit" in session
assert session.index("!reachable_topic_root(f)") < session.index("pending.options.size()>=topic_offer_limit")
assert "admitted.push_back(i)" in session and "topics_.push_back(std::move(frames[i]))" in session
# Inspect can see valid native effects on a later node even when no original
# path from the ACTOR root reaches it. Do not spend one of eight rows on it.
inspect = native.split("std::optional<GraphInspection> inspect_graph(", 1)[1].split("void quarantine(", 1)[0]
admission = inspect.index("!sd::Session::reachable_topic_root(frame)")
assert inspect.index("if(resume_graph){") < admission < inspect.index("if(frame.effects.empty()){")
assert "other_topics&&!topic&&!intro_start&&!stock_pripyat_start::topic(frame.graph.id)" in inspect
assert inspect.index("!sd::valid(frame)") < admission < inspect.index("other_topics->size()>=sd::topic_offer_limit-1")
assert "remember_passive(passive_hubs,hub_labels)" in inspect and "remember_passive(story_inquiries,inquiry_labels)" in inspect
assert "labels.insert(frame.graph.get(\"0\")->label).second" in inspect
assert inspect.index("append_passive(passive_hubs)") < inspect.index("append_passive(story_inquiries)")
# Bound proof: retaining the first K DISTINCT passive labels in each
# priority tier is equivalent to unbounded insertion into K available
# display slots, including collisions with later-discovered quest labels.
def merge(tiers, k, bounded):
    out = []
    for tier in tiers:
        candidates = list(dict.fromkeys(tier))
        if bounded:
            candidates = candidates[:k]
        for label in candidates:
            if len(out) < k and label not in out:
                out.append(label)
    return out
for k in (1, 2, 3):
    for seq in product("abcd", repeat=6):
        for a,b in ((1,4),(2,5),(0,4),(3,3)):
            tiers = (seq[:a],seq[a:b],seq[b:])
            assert merge(tiers,k,True) == merge(tiers,k,False)
print("STOCK_CATALOGUE_CAPACITY_OK: root viability before admission; bounded unique fallbacks match reference")
