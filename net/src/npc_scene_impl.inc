// A volatile, bounded render-only sample, separate from the durable host save and AI state.
npc_scene::View npc_image;
native_npc_identity::Rows npc_identity_rows; // actual alive canonical rows captured with matching ON image
std::uint32_t npc_sequence{};
Clock::time_point npc_observed{},npc_sampled{};
npc_scene::Mirror npc_mirror;
bool scene_requested=false;
std::optional<npc_scene::Camera> camera_pose;
std::uint32_t camera_sequence{};
Clock::time_point camera_observed{},camera_sampled{},camera_received{};
npc_scene::CameraMirror camera_mirror;
bool flush_camera(ENetPeer* peer,Probe& p,Clock::time_point now){
    if(!p.camera||!p.offered||!p.query_mark||!camera_sequence||p.camera_sent==camera_sequence)return true;
    // Never refresh a stale coordinate just because a reliable queue drains.
    auto pose=(now-camera_observed<std::chrono::milliseconds(400))?camera_pose:std::nullopt;
    if(!send_bytes(peer,npc_scene::wire::camera_encode({*p.offered,camera_sequence,pose})))return false;
    p.camera_sent=camera_sequence;return true;
}
bool host_preview_requested=false;
std::optional<npc_scene::HostActor> host_preview_actor;
std::uint32_t host_preview_sequence{};
Clock::time_point host_preview_sampled{},host_preview_received{};
npc_scene::HostMirror host_preview_mirror;
bool flush_host_preview(ENetPeer* peer,Probe& p,Clock::time_point now){
    if(!p.host_preview||!p.offered||!p.query_mark||!host_preview_sequence||p.host_preview_sent==host_preview_sequence)return true;
    const auto actor=(now-host_preview_sampled<std::chrono::milliseconds(400))?host_preview_actor:std::nullopt;
    if(!send_bytes(peer,npc_scene::wire::host_encode({*p.offered,host_preview_sequence,actor})))return false;
    p.host_preview_sent=host_preview_sequence;return true;
}
bool flush_npc(ENetPeer* peer,Probe& p,Clock::time_point now){
    if(!p.scene||!p.offered||!p.query_mark||!npc_image||now-npc_observed>std::chrono::milliseconds(600))return true;
    const bool removed_pending=p.scene_page&&npc_scene::removed_or_replaced(p.scene_page->rows,npc_image->rows);
    // Keep an exact frozen image to the page boundary. Dense 512-row
    // legacy scenes need as many as 26 small pages, so the former 600 ms
    // restart at 10 FPS would repeatedly discard before finishing. A fresh
    // host observation and immediate membership-change revocation still
    // precede every send, including on a slow/busy transport.
    const auto assembly_budget=p.scene_page&&p.scene_page->rows.size()>256?
        std::chrono::milliseconds(1000):std::chrono::milliseconds(600);
    if(p.scene_page&&(removed_pending||now-p.scene_started>=assembly_budget)){p.scene_page.reset();p.scene_offset=0;}
    if(!p.scene_page){
        const bool withdrawal=npc_image->rows.empty()||removed_pending||
            (p.scene_last&&npc_scene::removed_or_replaced(p.scene_last->rows,npc_image->rows));
        if(p.scene_sent==npc_image->sequence||(!withdrawal&&now-p.scene_started<std::chrono::milliseconds(180)))return true;
        p.scene_page=npc_image;p.scene_offset=0;p.scene_started=now;
    }
    const auto& img=*p.scene_page;
    // At most six pages for dense scenes, three for ordinary scenes. Retain
    // the same per-peer transport-wide reliable backlog gate for EACH page.
    const unsigned burst=img.rows.size()>256?6:3;
    for(unsigned i=0;i<burst;++i){
        const auto last=std::min<std::size_t>(img.rows.size(),p.scene_offset+npc_scene::page_size);
        npc_scene::Page f{*p.offered,img.sequence,std::uint16_t(img.rows.size()),p.scene_offset,
            {img.rows.begin()+p.scene_offset,img.rows.begin()+last}};
        const auto bytes=npc_scene::wire::encode(f);
        if(bytes.empty())return false;
        if(!probe_scene_room(peer,bytes.size()))break;
        if(!send_bytes(peer,bytes))return false;
        p.scene_offset=std::uint16_t(last);
        if(last==img.rows.size()){p.scene_sent=img.sequence;p.scene_last=p.scene_page;p.scene_page.reset();break;}
    }
    return true;
}
