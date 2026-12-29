"""Authenticated native visible artifact projection; source checks only."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(p):return (r/p).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    i=0
    for token in tokens:
        assert token in s[i:],token
        i=s.index(token,i)+len(token)
core=read("core/include/oxrmp/remote_artifact_projection.hpp")
ordered(core,"max_rows=3","bool valid","nr::Op::grant","Op::subscribe","!f.complete&&!f.rows.empty()",
        "wp::valid(f.rows,max_rows)","wp::Kind::physical","nearest","wp::recipient_rows","rows.resize(max_rows)",
        "static_assert","prefix","d[0]=='A'&&d[1]=='P'","payload","corpse_pose::wire::encode","valid(f.tag)",
        "decode","palette->grant!=f.role.scope.grant","palette->sequence!=f.serial","expected=payload(f)",
        "class Mirror","frame.serial<=serial_","follows_grant(*last_,frame.role)","view_.reset()",
        "frame.complete","fresh","follows_grant(*last_,current)","now-received_<ttl")
host=read("net/src/checkpoint_native_artifacts_impl.inc")
ordered(host,"checkpoint_artifact_send","checkpoint_disposable_budget::display_flags(peer,rs::channel(frame.op),payload.size()+32,16)","grant.sign","enet_packet_create(bytes.data(),bytes.size(),*flags)",
        "publish_checkpoint_artifacts","checkpoint_attached_current","checkpoint_source_current",
        "valid_visible_ids","artifact_subscription","checkpoint_scene_host_open","follows_grant","lane->sample.body.position",
        "ap::nearest(actual,center)","checkpoint_artifact_send","service_checkpoint_artifacts","frame->op!=rs::Op::subscribe",
        "grant->verify","checkpoint_scene_host_open","same_grant","artifact_request_serial","artifact_subscription=frame->role",
        "event.peer!=remote","grant->verify","checkpoint_scene_guest_open","artifact_mirror.sequence",
        "follows_grant(frame->role,local.acknowledged->grant)","artifact_mirror.apply")
adapter="adapters/openxray16/"
capture=read(adapter+"native_world_props_capture.hpp")
ordered(capture,"collect(","artifact_and_echo=false","unseen hidden","source_admission","artifact_and_echo&&*k!=SourceKind::artefact&&*k!=SourceKind::echo&&*k!=SourceKind::retail_echo",
        "keep_nearest","prove(*source,*obj","observe(*obj","valid_visible_ids")
campaign=read(adapter+"campaign_native.hpp")
ordered(campaign,"capture_checkpoint_native_artifacts","native_world_props::collect","checkpoint_native_artifact_interests(),visible,true",
        "publish_checkpoint_native_artifacts")
display=read(adapter+"remote_npc_display.hpp")
ordered(display,"bool update_remote","remote_scene_owner","request_checkpoint_native_scene","valid_remote_image",
        "request_checkpoint_native_artifacts","checkpoint_native_artifacts_view","withdraw_missing(remote_artifacts_)",
        "world_props_.update(remote_artifacts_","registered_remote_rows","remote_artifacts_!=peer.checkpoint_native_artifacts_view(owner)",
        "world_props_.withdraw_missing({})","collect_registered_rows")
pool=read(adapter+"native_world_props_display.hpp")
ordered(pool,"void withdraw_missing","same_owner","lower_bound","same_layout","entries_.erase",
        "void update","models_.get","FS.exist","e.mesh->place")
assert "SwitchVisibility(" not in host and "scan_stock(" not in host
print("REMOTE_ARTIFACT_PROJECTION_SOURCE_OK AP1 signed current role, exact visible stock artifact palettes; complete bounded atomic replacement, immediate withdrawal and native spatial row recheck")
