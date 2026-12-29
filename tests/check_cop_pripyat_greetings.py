#!/usr/bin/env python3
"""Source-only negotiated original NPC opening admission, ownership and presentation."""
from pathlib import Path
import argparse,zipfile,xml.etree.ElementTree as ET
ap=argparse.ArgumentParser();ap.add_argument("engine",type=Path);ap.add_argument("--private-input",type=Path);args=ap.parse_args()
root=Path(__file__).resolve().parents[1]
def read(n):return (root/n).read_text()
g=read('adapters/openxray16/stock_dialogue_graph.hpp')
native=read('adapters/openxray16/typed_stock_native.inc')
codec=read('core/include/oxrmp/native_guest_dialogue.hpp')
legacy=read('core/include/oxrmp/native_guest_actor.hpp')
probe=read('net/src/dropin_impl.inc')
auth=read('core/src/remote_member_auth.cpp')
cap=read('core/include/oxrmp/checkpoint_transfer.hpp')
assert all(x in g for x in ('if(!p::topic(f.graph.id)||!valid(f)||!f.scope.managed)return {}','f.graph.id==p::evacuation?"11":"0"','line->text.empty()','!f.eligible.count(line->id)'))
assert 'graph->get("12")' in native and 'StringTable().translate(line->text.c_str())' in native
assert native.index('start_dialog()!=start')<native.index('sd::opening_text_key(result->frame)')
assert native.index('const auto opening=inspected->opening;')<native.index('sd::automatic_evacuation(inspected->frame)')
assert all(x in native for x in ('original_request->request().verb==native_guest_dialogue::Verb::begin','if(!opening.empty()&&!live_begin())return {};','!live_begin()||!native_guest_dialogue::valid(preview)','return {Status::offered,std::move(offer),inspected->npc,{},opening,exact}'))
assert all(x in codec for x in ("d[1]=='V'&&d[2]==17","Bytes out{'O','V',17,op}",'if(!o.selected.empty())return false','valid_dialogue_label(o.npc_reply,opening_text_max)&&opening_fits(o)','return o.npc_reply.empty()&&empty(o.contact)'))
assert 'capability=0x4f43504eu' in cap and 'OXRMP-REMOTE-MEMBER-OCPN-v1' in auth
assert 'previous_capability=0x4e505342' in legacy and 'capability=0x4e505343' in legacy
assert probe.index('if(e.data==native_guest_actor::previous_capability){drop_probe(e.peer);return true;}')<probe.index('const bool managed=e.data==native_guest_actor::capability')<probe.index('peer.native_guest_capable=managed')
watch=read('net/src/checkpoint_dialogue_watch_impl.inc')
assert 'nd::accepted(d.current.status)&&!d.current.selected.empty()' in watch and 'speech?d.current.npc_reply:std::string{}' in watch
assert 'if(!nd::accepted(outcome.status)' in read('net/src/checkpoint_native_dialogue_impl.inc')
assert 'if(!nd::accepted(result.status)' in read('net/src/native_guest_dialogue_impl.inc')
assert all(x in codec for x in ('opening_text_max=768,reply_limit=1200,opening_reply_limit=2048','c::put(b,s.size(),2)','n>opening_text_max','r.value.status==Status::offered)put_opening','n>receipt_budget(f.value)','size()<=ordinary_limit'))
assert 'dialogue_view::opening_label(translation.c_str(),dialogue_hud::russian())' in native
assert 'return line->text;' in g
assert 'nd::wire::receipt_budget(d.response->second)' in read('net/src/native_guest_dialogue_impl.inc')
assert 'probe_pose_room(peer,nd::wire::ordinary_limit)' in read('net/src/native_guest_dialogue_impl.inc')
assert 'pending.verb==nd::Verb::begin?nd::wire::limit:nd::wire::ordinary_limit' in read('net/src/native_guest_dialogue_endpoint.inc')
assert 'nd::wire::limit+32' in read('core/include/oxrmp/remote_native_dialogue.hpp')
assert 'static_assert(limit<=checkpoint_transfer::packet_limit' in read('core/include/oxrmp/remote_native_dialogue.hpp')
assert 'static_assert(native_guest_dialogue::wire::limit<=max_offer_packet' in read('net/src/native_guest_dialogue_impl.inc')
assert 'request.verb==nd::Verb::begin?rd::wire::limit:rd::wire::ordinary_limit' in read('net/src/checkpoint_native_dialogue_endpoint.inc')
if args.private_input:
    with zipfile.ZipFile(args.private_input/'configs.zip') as archive:
        strings=ET.fromstring(archive.read('configs/text/rus/st_dialogs_pripyat.xml').decode('cp1251'))
        keys=['pri_a17_military_base_commander_task_dialog_0','pri_a17_got_gauss_0',
              'pri_a17_military_colonel_kovalski_evacuation_start_11','pri_a17_military_colonel_kovalski_evacuation_start_12']
        lengths=[len(strings.find(f'string[@id="{key}"]').findtext('text').encode('utf-8')) for key in keys]
        assert all(0<n<=768 for n in lengths) and max(lengths)>255
print('PASS: original private NPC-first greeting only on live Begin; OCPN/OV17/NPSC reject old dialogue contract, no synthetic public speech (source only).')
