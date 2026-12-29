"""Verify the marked-party route enters from the actual local stock actor sender."""
from pathlib import Path
import sys
r=Path(__file__).resolve().parents[1]
def read(n): return (r/n).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    for token in tokens:
        at=s.index(token)
        s=s[at+len(token):]
eng=Path(sys.argv[1])/"src/xrGame"
ordered((eng/"game_sv_single.cpp").read_text(encoding="utf-8-sig"),"bool game_sv_Single::change_level(NET_Packet& net_packet, ClientID sender)", "alife().change_level(net_packet)")
ordered((eng/"level_changer.cpp").read_text(encoding="utf-8-sig"),"void CLevelChanger::feel_touch_new(", "if (m_bSilentMode)", "p.w_begin(M_CHANGE_LEVEL)", "Level().Send(p", "pGameSP->ChangeLevel(")
patch=read("tools/patch_checkpoints.py")
ordered(patch, "return !oxrmp::checkpoints::requires_shared_world();", "stock_party_route_sender(sender.value())", "checkpoints::gate_exit(net_packet)", "alife().change_level(net_packet);")
runtime=read("adapters/openxray16/party_rollback_runtime.inc")
ordered(runtime, "bool stock_local_actor_sender(", "owner_epoch!=native::connection_epoch()", "g_actor->ID()!=0", "!matching_host_actor()", "stock_story_actor_identity::exact(*g_actor,*story)", "local->ID.value()==sender", "local->flags.bLocal&&local->flags.bConnected", "host.ID_to_client(local->ID)==local", "story->owner==local&&story->owner->owner==story", "host.ID_to_entity(0)==story", "sim.objects().object(0,true)==story")
ordered(runtime, "bool stock_party_route_sender(", "if(!menu_host_package_requested()||dropin_local::opt_in())return true", "return native::is_host()&&native::shared_campaign()&&impl::stock_local_actor_sender(sender)")
# Original CoP uses actor class S_ACTOR (script factory pair), not
# necessarily a direct CSE_ALifeCreatureActor/O_ACTOR instance. Every
# native writer, dormant recovery and first host export must use the same
# canonical exact stock actor identity, never an unrestricted cast.
assert runtime.count('stock_story_actor_identity::exact(*g_actor,*story)')==5
assert 'typeid(*story)!=typeid(CSE_ALifeCreatureActor)' not in runtime and 'story->m_tClassID==CLSID_OBJECT_ACTOR' not in runtime
print("STOCK_PARTY_TRAVEL_SENDER_OK check actual native actor-local connection before freezing party or accepting stock route")
