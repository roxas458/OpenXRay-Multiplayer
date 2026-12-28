"""Source acceptance: closed stock CoP field/armor domains. Not a game test."""
import re
from pathlib import Path
src=Path(__file__).resolve().parents[1]/"adapters/openxray16"
read=lambda name:(src/name).read_text()
stock=read("managed_zone_stock_native.hpp")
field=stock.split("bool worn_cop_field",1)[1].split("inline bool",1)[0]
rad=field.split("if(type==ALife::eHitTypeRadiation){",1)[1].split("    }",1)[0]
alias,main=rad.split('return zone.GetClassId()==xray::make_clsid("ZS_RADIO")',1)
def section_set(s):
    return set(re.findall(r'strcmp\(name,"([^"]+)"\)',s))
suffixes=("","_weak","_average","_strong")
assert section_set(alias)=={"zone_radioactive"+s for s in suffixes}
assert section_set(main)=={"zone_field_radioactive"+s for s in suffixes}
for stem in ("zone_field_radioactive","zone_radioactive"):
    for suffix in ("","_weak","_average","_strong"):
        assert '"'+stem+suffix+'"' in stock
assert "zone.GetClassId()==CLSID_Z_RADIO" in stock.split("bool worn_cop_field",1)[1].split("inline bool",1)[0]
ruck=read("managed_stock_ruck.hpp")
assert "original_field?K::acidic_field:K::chemical_burn" in ruck
assert "original_field?K::thermal_field:K::light_burn" in ruck
assert "kind=original_material?K::radiation_material:K::radiation_field" in ruck
session=read("remote_zone_registry.inc")
assert "HitArtefactsOnBelt(*power,type)==*power" in session
reg=read("managed_zone_registry.inc")
assert "worn_cop_field(*zone,type)" in reg
hand=read("managed_supply_checkpoint.hpp").split("bool note_jacket_wear",1)[1].split("bool echo_activation_source",1)[0]
assert "Kind::radiation_field" in hand and "expected.metabolism->radiation_bits=audited.metabolism->radiation_bits" in hand
assert "if(!(expected==audited))return false" in hand
native=read("managed_zone_damage_native.inc")
rad=native.split("const float one_delta=",1)[1].split("    if(field){",1)[0]
assert "(armor?armor->effective:power)*GetHitImmunity(type)" in rad
assert "if(worn_field)*attempted=true" in rad and "GetHealth()!=hp" in rad and "OXRMP_CapturePsyHealth(owner,outfit)!=psy" in rad
assert "meta::capture_psy(GetPsyHealth())!=expected_psy" in native
print("WORN_COP_FIELD_DOMAINS_SOURCE_OK exact class x section, per-dose radiation/acid/thermal/psyche armor, original condition ownership")
