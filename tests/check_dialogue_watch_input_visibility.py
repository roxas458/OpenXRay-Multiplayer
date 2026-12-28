#!/usr/bin/env python3
"""Source regression: input is not proof of a visible answer or a fresh F10 feed."""
from pathlib import Path
src = Path(__file__).resolve().parents[1] / "adapters/openxray16"
read = lambda file: (src / file).read_text(encoding="utf-8-sig")
watch = read("dialogue_watch_display.hpp")
publish = watch.split("void publish()", 1)[1].split("public:", 1)[0]
keys = watch.split("bool input(", 1)[1].split("void update(", 1)[0]
update = watch.split("void update(", 1)[1].split("bool draw(", 1)[0]
assert "state_.at=" not in publish and "state_.at=" not in keys, "scrolling must not renew the observation"
assert "state_.fresh(" in keys and "old_first!=state_.first" in keys, "ignore old content and page boundaries"
assert "state_.at=now" in update and "frame->fresh(" in watch, "only the observation owner renews the lease"
hud = read("dialogue_hud.hpp")
managed = read("managed_dialogue_display.hpp")
skin = read("dialogue_card_skin.hpp")
assert "!Device.b_is_Active" in hud and "!Device.b_is_Active" in managed, "CGameFont::Out skips inactive windows"
assert "readable_option(parts,required_prefix)" in skin and "readable_option(parts,prefix)" in hud
assert "parts.front().size()<=required_prefix.size()" in skin
assert "substr(required_prefix.size())==\"...\"" in skin
reply = hud.split("if(reveal){", 1)[1].split("commit(std::move(menu))", 1)[0]
assert "prefix+data->options[page.first()+i]" in reply and reply.index("1,prefix)") < reply.index("++shownRows")
print("DIALOGUE_INPUT_VISIBILITY_SOURCE_OK")
