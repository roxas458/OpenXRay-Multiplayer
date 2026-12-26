#!/usr/bin/env python3
"""Read-only verified stock shelter point containment and optional OV6 audit."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
pin=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
stock=(pin/'src/xrGame/script_game_object.cpp').read_text()
assert 'return (space_restrictor->inside(sphere));' in stock and 'return (inside(position, EPS_L));' in stock
source=(root/'adapters/openxray16/managed_shelter_native.hpp').read_text()
assert 'visit_managed_attention' in source and 'guest.Position()' in source and 'sphere.R=EPS_L' in source and 'target->inside(sphere)' in source
assert 'host_world_row' in source and 'CSE_ALifeSpaceRestrictor' in source and 'entity.shapes.size()' in source
assert 'observe_native_shelter_contact' in source and 'clear_native_shelter_contacts' in source
endpoint=(root/'net/src/native_atmosphere_endpoint.inc').read_text()
impl=(root/'net/src/native_atmosphere_impl.inc').read_text()
codec=(root/'core/include/oxrmp/native_atmosphere.hpp').read_text()
assert 'for(const auto op:{ns::Op::subscribe,ns::Op::subscribe_contact,ns::Op::subscribe_latest,ns::Op::subscribe_idle,ns::Op::subscribe_burst})' in endpoint
assert 'ns::wire::encode({op,scope,0,{}})' in endpoint and 'native_atmosphere_retry.due(op,now)' in endpoint
assert 'native_guest_role_current(lease)' in endpoint and 'solved.step!=step' in endpoint
assert 'stage.contact_requested?ns::Op::contact_snapshot:ns::Op::snapshot' in impl
assert 'actor.identity->body.position==stage.contact->contact.position' in impl
assert 'view->contact->position==own.body.position' in codec and 'contact.role=r.get(8)' in codec
assert 'f->op==ns::Op::contact_snapshot&&!native_atmosphere_contact_requested' in impl
runtime=(root/'adapters/openxray16/runtime_impl.hpp').read_text()
assert runtime.index('native_guest_host_runtime::update();') < runtime.index('managed_shelter_native::refresh_owner_frame();')
print('PINNED_MANAGED_SHELTER_CONTACT_SOURCE_OK (actual marked host restrictor point, own negotiated scoped receipt; no safety claim)')
