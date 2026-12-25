void flush_journal(ENetPeer* peer,Member& m,Clock::time_point now) {
    auto& cursor=m.journal;
    if(!m.ready || !journal_host.book() || now<cursor.next ||
       (!cursor.active&&cursor.sent==journal_host.book()))return;
    if(party_profile::is_campaign(profile) && (!ground_open() || (cursor.active && cursor.active->epoch!=ground_generation) ||
       m.ground_gate_sent!=ground_generation || journal_host.book()->epoch!=ground_generation))return;
    if(peer->reliableDataInTransit>=32*1024 || enet_list_size(&peer->outgoingSendReliableCommands)>=48)return;
    if(!cursor.active){
        auto next=journal_host.book();
        auto header=journal_plan(level(),cursor.sent,next);
        Message msg{Kind::journal_header,1};msg.journal_header=header;
        if(!send_bulk(peer,msg))return;
        cursor.next=now+std::chrono::milliseconds(25);
        cursor.active=std::move(next);cursor.header=header;cursor.pos=header.prefix;
    }
    const auto end=cursor.header.count-cursor.header.suffix;
    for(unsigned budget=0;budget<8 && cursor.pos<end;++budget){
        Message msg{Kind::journal_row,1};
        msg.journal_piece={level(),cursor.active->revision,cursor.pos,cursor.active->rows[cursor.pos],cursor.active->epoch};
        if(!send_bulk(peer,msg))return;
        cursor.next=now+std::chrono::milliseconds(25);
        ++cursor.pos;
    }
    if(cursor.pos==end){cursor.sent=std::move(cursor.active);cursor.header={};cursor.pos=0;}
}
