// A volatile, bounded render-only sample, separate from the durable host save and AI state.
npc_scene::View npc_image;
std::uint32_t npc_sequence{};
Clock::time_point npc_observed{},npc_sampled{},npc_received{};
npc_scene::Mirror npc_mirror;
bool scene_requested=false;
bool flush_npc(ENetPeer* peer,Probe& p,Clock::time_point now){
    if(!p.scene||!p.offered||!p.query_mark||!npc_image||now-npc_observed>std::chrono::milliseconds(600))return true;
    if(p.scene_page&&now-p.scene_started>=std::chrono::milliseconds(600)){p.scene_page.reset();p.scene_offset=0;}
    if(!p.scene_page){
        if(p.scene_sent==npc_image->sequence||now-p.scene_started<std::chrono::milliseconds(180))return true;
        p.scene_page=npc_image;p.scene_offset=0;p.scene_started=now;
    }
    const auto& img=*p.scene_page;
    // Up to three small pages per frame let a dense zone finish inside the freshness
    // window even at 10 FPS. Keep the existing transport-wide reliable backlog limit.
    for(unsigned i=0;i<3&&peer->reliableDataInTransit<12288&&enet_list_size(&peer->outgoingCommands)<24;++i){
        const auto last=std::min<std::size_t>(img.rows.size(),p.scene_offset+npc_scene::page_size);
        npc_scene::Page f{*p.offered,img.sequence,std::uint16_t(img.rows.size()),p.scene_offset,
            {img.rows.begin()+p.scene_offset,img.rows.begin()+last}};
        if(!send_bytes(peer,npc_scene::wire::encode(f)))return false;
        p.scene_offset=std::uint16_t(last);
        if(last==img.rows.size()){p.scene_sent=img.sequence;p.scene_page.reset();break;}
    }
    return true;
}
