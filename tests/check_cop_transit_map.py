"""Source audit only: every restricted CoP level gate shares one exact catalog.
No compilation or game launch. Real original level transitions remain authoritative.
"""
from pathlib import Path
import re
r = Path(__file__).resolve().parents[1]
def read(n): return (r / n).read_text(encoding="utf-8-sig")
catalog = read("core/include/oxrmp/cop_campaign_maps.hpp")
expected = ["zaton", "jupiter", "jupiter_underground", "pripyat", "labx8"]
assert re.findall(r'"openxray16:([a-z0-9_]+)"', catalog) == expected
assert 'candidate == adapter' in catalog and 'candidate == name_of(adapter)' in catalog
a = "adapters/openxray16/"
gates = {
    a+"static_surface_native.inc": ["cop_campaign_maps::has_name(n)", "remote_entry::mounted", "FS.file_list_close", "Level_ID", "p.world.current"],
    a+"prepared_guest_binding.hpp": ["cop_campaign_maps::has_name(s.level)", 's.offer.target.adapter!="openxray16:"+s.level', "s.host.member!=s.member.player()"],
    a+"managed_rejoin.hpp": ["cop_campaign_maps::has_adapter(adapter)", "fresh.world==old.previous.world"],
    a+"cross_shared_rejoin.hpp": ["cop_campaign_maps::has_adapter(name)", "!stock_map(target.adapter)"],
    a+"cold_shared_rejoin.hpp": ["cop_campaign_maps::has_adapter(name)", "stock_map(p.adapter)&&f.world.valid()"],
    "core/include/oxrmp/remote_native_load_vote.hpp": ["cop_campaign_maps::adapters", "level==campaign_level_id(adapter)", "return nullptr;", "stock_map(b.level)&&target_ok(b)"],
    "tools/patch_persistent_guest_frontend.py": ["cop_campaign_maps::has_name(name)", "!pLevel || !name || game || Server || bReady", "xr_strcmp(map_data.m_name.c_str(),name)"],
    a+"remote_checkpoint_scene_owner.inc": ['std::string_view(map)=="jupiter_underground"', 'u8"Путепровод «Припять-1»"', 'std::string_view(map)=="labx8"', 'u8"Лаборатория X8"'],
}
for path, tokens in gates.items():
    text = read(path)
    for token in tokens: assert token in text, (path, token)
# A mod graph can contain perfectly valid vertices outside this managed
# campaign. Never retire active roles for an unsupported destination.
route = read(a+"private_route_native.inc").split("bool prepare_menu_host(", 1)[1].split("bool remote_menu_carry()", 1)[0]
order = ["no_private_members(transfer)", "!cop_campaign_maps::has_name(target)", "capture_remote_travel(", "Travel::begin("]
assert [route.index(x) for x in order] == sorted(route.index(x) for x in order)
print("COP_TRANSIT_MAP_SOURCE_OK five exact level names across mounted guest, native actor, recovery and ballot; no stock travel bypass")
