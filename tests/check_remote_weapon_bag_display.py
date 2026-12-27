"""Source-only generic weapon/stock atlas presentation and optional private local CoP oracle."""
from pathlib import Path
import argparse,re,zipfile
ROOT=Path(__file__).resolve().parents[1]
def read(path):return (ROOT/path).read_text(encoding="utf-8")
def ordered(text,*markers):
    pos=0
    for m in markers:
        p=text.find(m,pos);assert p>=0,m;pos=p+len(m)
display=read("adapters/openxray16/remote_private_bag_display.hpp")
ordered(display,'__has_include("oxrmp/native_weapon_catalog.hpp")','OXRMP_PRIVATE_BAG_WEAPON_DISPLAY_PRESENT',
        "installed_value","pSettings->section_exist(sect)","pSettings->line_exist(sect,key)","std::from_chars",
        "listed_ammo","stock_family","WP_PM","WP_HPSA","WP_LR300","WP_AK74","WP_GROZA","WP_VAL",
        "WP_BM16","WP_ASHTG","WP_SVD","WP_SVU","WP_RG6","WP_RPG7",
        "original_weapon_section","personal::Kind::weapon","nw::valid(*row.native_weapon)",
        "personal::condition_value(row)","row.rounds>personal::magazine_capacity(row)","nw::find(actual.section)",
        "nw::ammo_section(actual.ammo)","catalog->family!=actual.family",'installed_value(catalog->name,"class")',
        'installed_number(catalog->name,"slot")','installed_number(catalog->name,"ammo_mag_size")',
        'installed_value(catalog->name,"ammo_class")','*cls!=family','*slot!=std::uint8_t(actual.slot)',
        '*capacity!=actual.capacity','!listed_ammo(*ammo_class,ammo)','actual.addons&check.bit','*status!=2u',
        'return catalog->name','original_section','original_weapon_section(row)','return section(row.kind)',
        'loaded_capacity','personal::magazine_capacity(row)','icon_rect','installed_number(sect,"inv_grid_x")',
        'original_section(row)','icon_rect(sect)',
        'StringTable().translate','Weapon (local configuration unavailable)','loaded_capacity(row)',
        'std::to_string(row.rounds)+"/"+std::to_string(capacity)','actual.misfire','actual.addons&1u',
        'actual.addons&2u','actual.addons&4u')
assert 'return "wpn_pm"' not in display[display.index("original_weapon_section("):display.index("inline const char* original_section")]
assert "F_entity_Create(" not in display and "CInventoryItem(" not in display
print("REMOTE_GENERIC_WEAPON_ATLAS_SOURCE_OK typed closed stock section, original local class/slot/ammo/capacity, bounded exact atlas fields, actual magazine/condition/addons; no guessed variant")
ap=argparse.ArgumentParser()
ap.add_argument("--configs",type=Path)
ap.add_argument("--catalog",type=Path,default=ROOT/"core/include/oxrmp/native_weapon_catalog.hpp")
args=ap.parse_args()
if args.configs:
    text=args.catalog.read_text(encoding="utf-8")
    entries=re.findall(r'\{Section::(\w+),Family::(\w+),"([^"]+)"\}',text)
    families=dict(re.findall(r'case F::(\w+):return "([^"]+)"',display))
    sections={}
    with zipfile.ZipFile(args.configs) as z:
        for name in z.namelist():
            if not re.fullmatch(r'configs/weapons/[^/]+\.ltx',name):continue
            current=None
            for line in z.read(name).decode("cp1251",errors="strict").splitlines():
                line=line.split(";",1)[0].strip()
                m=re.match(r"\[([^]]+)\]\s*(?::\s*(.*))?",line)
                if m:
                    current=m[1].strip()
                    sections[current]=({},[x.strip() for x in (m[2] or "").split(",") if x.strip()])
                    continue
                if current and "=" in line:
                    k,v=map(str.strip,line.split("=",1));sections[current][0][k]=v
    def prop(s,k,seen=()):
        if s in seen or s not in sections:return None
        own,bases=sections[s]
        if k in own:return own[k]
        for base in reversed(bases):
            v=prop(base,k,seen+(s,))
            if v is not None:return v
    assert entries
    for _,family,section in entries:
        assert prop(section,"class")==families[family],section
        assert prop(section,"slot") in ("1","2"),section
        assert 1<=int(prop(section,"ammo_mag_size"))<=255,section
        x,y,w,h=[int(prop(section,k)) for k in ("inv_grid_x","inv_grid_y","inv_grid_width","inv_grid_height")]
        assert 0<=x<128 and 0<=y<128 and 0<w<=16 and 0<h<=16 and x+w<=128 and y+h<=128,section
        assert prop(section,"inv_name") and prop(section,"ammo_class"),section
    print(f"PRIVATE_COP_WEAPON_ATLAS_ORACLE_OK {len(entries)}/{len(entries)} original inherited stock sections; only derived proof, no retail resources emitted")
