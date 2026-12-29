#include "oxrmp/party_profile.hpp"
#include "oxrmp/protocol.hpp"
#include <utility>
#include "oxrmp/journal_wire.hpp"
namespace oxrmp {
namespace {
void put(Bytes& b, std::uint64_t n, unsigned count) {
    for(unsigned i=0;i<count;++i) b.push_back(static_cast<std::uint8_t>(n>>(8*i)));
}
template<class Rows> bool unique_rows(const Rows& rows) {
    if(rows.empty() || rows.size()>campaign_batch_size) return false;
    for(std::size_t i=0;i<rows.size();++i)
        for(std::size_t j=0;j<i;++j) if(rows[i].id==rows[j].id) return false;
    return true;
}
void put_label(Bytes& b,const std::string& text) {
    put(b,text.size(),1); b.insert(b.end(),text.begin(),text.end());
}
void put_choice(Bytes& b,const DialogueChoice& c) {
    put(b,c.sequence,4);put(b,c.generation,4);put(b,c.level,8);put(b,c.npc,8);put(b,c.dialogue,8);put(b,c.phrase,8);
}
bool text_ok(const std::string& s) {
    if(s.empty() || s.size()>128) return false;
    for(unsigned char c:s) if(c<33 || c>126) return false;
    return true;
}
bool profile_ok(const Profile& p) {
    return (!party_profile::reserved(p.manifest)||party_profile::is_campaign(p))
        && static_cast<unsigned>(p.game)<=static_cast<unsigned>(Game::custom)
        && p.protocol!=0 && text_ok(p.adapter) && text_ok(p.manifest);
}
}
bool valid_pose(const Pose& p) {
    if(!p.sequence || p.health>1000 || p.moving>1 || p.body_yaw < -18000 || p.body_yaw > 18000
        || !valid_loadout(p.equipment,p.detail) || !valid_motion(p.motion,p.direction)) return false;
    for(auto x:p.position) if(x < -100000000 || x > 100000000) return false;
    int norm=0;
    for(auto x:p.look) { if(x < -1000 || x > 1000) return false; norm+=x*x; }
    return norm>=810000 && norm<=1210000;
}
Bytes encode(const Message& m) {
    auto k=static_cast<unsigned>(m.kind);
    if(journal_wire::kind(k))return journal_wire::encode_packet(m);
    if(!wire_kind(k)) return {};
    Bytes b{'O','X',static_cast<std::uint8_t>(wire_version),static_cast<std::uint8_t>(k)};
    if(m.kind==Kind::hello) {
        if(m.id || !profile_ok(m.profile)) return {};
        b.push_back(static_cast<std::uint8_t>(m.profile.game));
        put(b,m.profile.protocol,4);
        for(const auto* s:{&m.profile.adapter,&m.profile.manifest}) {
            b.push_back(static_cast<std::uint8_t>(s->size()));
            b.insert(b.end(),s->begin(),s->end());
        }
    } else {
        if(!m.id || (m.kind==Kind::welcome && m.id==1) || (m.kind==Kind::reject && m.id!=1)) return {};
        put(b,m.id,8);
        if(m.kind==Kind::pose) {
            if(!valid_pose(m.pose)) return {};
            put(b,m.pose.sequence,4);
            for(auto x:m.pose.position) put(b,static_cast<std::uint32_t>(x+100000000),4);
            for(auto x:m.pose.look) put(b,static_cast<std::uint32_t>(x+1000),2);
            b.push_back(m.pose.moving);
            put(b,static_cast<std::uint32_t>(int(m.pose.body_yaw)+18000),2);
            b.push_back(static_cast<std::uint8_t>(m.pose.motion));
            b.push_back(static_cast<std::uint8_t>(m.pose.direction));
            put(b,m.pose.appearance,8);
            for(auto slot:m.pose.equipment) put(b,slot,8);
            put(b,m.pose.health,2);put(b,m.pose.capture_ms,4);
            const auto& d=m.pose.detail;
            put(b,unsigned(d.outfit)|(d.addons_known?4u:0u)|(d.detector_active?8u:0u)|(d.torch_on?16u:0u),1);
            put(b,d.addons|(d.detector?8u:0u)|(d.torch?16u:0u),1);
            if(d.detector) put(b,d.detector,8);
            if(d.torch) put(b,d.torch,8);
        } else if(m.kind==Kind::agent_roster) {
            const auto& f=m.agent_roster;if(m.id!=1||!agent_roster::valid(f))return {};
            put(b,f.level,8);put(b,f.epoch,4);put(b,f.revision,4);put(b,f.complete,1);put(b,f.rows.size(),2);
            for(const auto& r:f.rows)put(b,*packed_agent_life::encode(r),agent_roster::width);
        } else if(m.kind==Kind::ground_gate) {
            if(m.id!=1||!m.ground.level||!m.ground.generation||m.ground.owner||m.ground.revision||!m.ground.drops.empty())return {};
            put(b,m.ground.level,8);put(b,m.ground.generation,4);
        } else if(m.kind==Kind::ground_report||m.kind==Kind::ground_snapshot) {
            const auto& f=m.ground;
            if(!ground_loot::valid(f)||(m.kind==Kind::ground_report?(m.id==1||m.id!=f.owner):m.id!=1))return {};
            put(b,f.level,8);put(b,f.generation,4);put(b,f.revision,4);put(b,f.owner,8);put(b,f.drops.size(),1);
            for(const auto& d:f.drops){
                put(b,d.token,4);put(b,d.section,8);
                for(auto x:d.position)put(b,std::uint32_t(x+100000000),4);
            }
        } else if(m.kind==Kind::environment) {
            if(m.id!=1||!encode_environment(b,m.environment))return {};
        } else if(m.kind==Kind::identity_request||m.kind==Kind::identity) {
            if((m.kind==Kind::identity_request&&m.id==1)||!valid_party_identity(m.identity))return {};
            put(b,m.identity.faction,8);put_label(b,m.identity.nickname);
        } else if(m.kind==Kind::reserve_snapshot) {
            if(m.id!=1||!reserve::valid(m.reserve_counts))return {};
            for(auto v:m.reserve_counts.general)b.push_back(v);
            for(auto v:m.reserve_counts.task)b.push_back(v);
        } else if(m.kind==Kind::action) {
            if(!valid_action(m.action)) return {};
            put(b,m.action.sequence,4);
            b.push_back(static_cast<std::uint8_t>(m.action.motion));
        } else if(m.kind==Kind::interact) {
            if(!valid_interaction(m.interaction)) return {};
            put(b,m.interaction.sequence,4); put(b,m.interaction.object,8); put(b,m.interaction.revision,4);
            b.push_back(static_cast<std::uint8_t>(m.interaction.action));
        } else if(m.kind==Kind::world_snapshot) {
            if(m.id!=1 || !valid_snapshot(m.world)) return {};
            put(b,m.world.object,8); put(b,m.world.state.revision,4);
            b.push_back(static_cast<std::uint8_t>(m.world.state.kind));
            b.push_back((m.world.state.open?1:0)|(m.world.state.locked?2:0));
        } else if(m.kind==Kind::item_transfer) {
            if(!valid_transfer(m.transfer)) return {};
            put(b,m.transfer.sequence,4); put(b,m.transfer.item,8); put(b,m.transfer.revision,4);
            b.push_back(static_cast<std::uint8_t>(m.transfer.destination.kind)); put(b,m.transfer.destination.id,8);
        } else if(m.kind==Kind::item_snapshot) {
            if(m.id!=1 || !valid_item(m.item)) return {};
            put(b,m.item.item,8); put(b,m.item.section,8); put(b,m.item.revision,4);
            b.push_back(static_cast<std::uint8_t>(m.item.owner.kind)); put(b,m.item.owner.id,8);
        } else if(m.kind==Kind::contents_snapshot) {
            if(m.id!=1 || !valid_contents(m.contents)) return {};
            put(b,m.contents.container,8); put(b,m.contents.revision,4);
            b.push_back(static_cast<std::uint8_t>(m.contents.sections.size()));
            for(const auto& e:m.contents.sections) { put(b,e.section,8); put(b,e.count,2); }
        } else if(m.kind==Kind::dialogue_observation) {
            if(!write_dialogue_observation(m.observation,[&](std::uint64_t v,unsigned n){put(b,v,n);},[&](const std::string& t){put_label(b,t);}))return {};
        } else if(m.kind==Kind::dialogue_offer) {
            if(m.id!=1 || !valid_dialogue_offer(m.offer)) return {};
            const auto& o=m.offer;
            put(b,o.generation,4);put(b,o.level,8);put(b,o.npc,8);put(b,o.dialogue,8);
            put_label(b,o.npc_label);put(b,o.options.size(),1);
            for(const auto& x:o.options) {put(b,x.phrase,8);put_label(b,x.label);}
        } else if(m.kind==Kind::dialogue_request) {
            if(m.id==1 || !valid_dialogue_choice(m.choice)) return {};
            put_choice(b,m.choice);
        } else if(m.kind==Kind::dialogue_invite) {
            const auto& v=m.invite;
            if(m.id==1 || !v.sequence || !v.level || !v.npc) return {};
            put(b,v.sequence,4);put(b,v.level,8);put(b,v.npc,8);put(b,v.generation,4);
        } else if(m.kind==Kind::dialogue_invite_reply) {
            const auto& v=m.invite_reply;
            if(m.id==1 || !v.sequence || v.result<DialogueResult::accepted || v.result>DialogueResult::duplicate) return {};
            put(b,v.sequence,4);put(b,static_cast<unsigned>(v.result),1);
        } else if(m.kind==Kind::dialogue_reply) {
            if(m.id==1 || !valid_dialogue_reply(m.reply)) return {};
            put(b,m.reply.sequence,4);put(b,m.reply.generation,4);put(b,static_cast<unsigned>(m.reply.result),1);
        } else if(m.kind==Kind::dialogue_event) {
            if(m.id!=1 || !valid_dialogue_event(m.event)) return {};
            put(b,m.event.speaker,8);put_choice(b,m.event.choice);put(b,m.event.task,8);
            put_label(b,m.event.label);put_label(b,m.event.npc_label);
            put(b,static_cast<std::uint8_t>(m.event.card.change),1);put_label(b,m.event.card.title);
        } else if(m.kind==Kind::rescue_command || m.kind==Kind::rescue_reply) {
            const bool command=m.kind==Kind::rescue_command;
            if(command!=(m.id==1)||!write_rescue(command,m.rescue,[&](std::uint64_t x,unsigned size){put(b,x,size);}))return {};
        } else if(m.kind==Kind::sync_command || m.kind==Kind::sync_reply) {
            if(!sync_encode(b,m.kind==Kind::sync_command,m.id,m.sync))return {};
        } else if(m.kind==Kind::handoff_request || m.kind==Kind::handoff_event) {
            if(!handoff_wire::valid(m.kind==Kind::handoff_event,m.id,m.handoff))return {};
            handoff_wire::write(m.handoff,[&](std::uint64_t x,unsigned n){put(b,x,n);});
        } else if(m.kind==Kind::agent_motion) {
            if(m.id!=1 || m.motions.empty() || m.motions.size()>agent_motion_batch_size)return {};
            put(b,m.motions.size(),1);
            for(std::size_t i=0;i<m.motions.size();++i){const auto& x=m.motions[i];
                if(!valid_agent_motion(x))return {};
                for(std::size_t j=0;j<i;++j)if(m.motions[j].id==x.id)return {};
                put(b,x.id,8);put(b,x.revision,4);put(b,x.baseline,4);put(b,x.stamp,4);
                for(auto v:x.position)put(b,std::uint32_t(v+100000000),4);
                put(b,unsigned(x.yaw+18000),2);
            }
        } else if(m.kind==Kind::agent_batch) {
            if(m.id!=1 || !unique_rows(m.agents)) return {};
            put(b,m.agents.size(),1);
            for(const auto& a:m.agents) {
                if(!valid_agent(a)) return {};
                put(b,a.id,8);put(b,a.section,8);put(b,a.level,8);put(b,a.revision,4);
                put(b,static_cast<std::uint8_t>(a.kind),1);put(b,static_cast<std::uint8_t>(a.life),1);
                for(auto x:a.position) put(b,static_cast<std::uint32_t>(x+100000000),4);
                put(b,static_cast<unsigned>(a.yaw+18000),2);put(b,a.health,2);put(b,a.story,4);put(b,a.hostile_to_host?1:0,1);put_label(b,a.name);
            }
        } else if(m.kind==Kind::quest_batch) {
            if(m.id!=1 || m.quests.size()>campaign_quest_batch_size || !unique_rows(m.quests)) return {};
            put(b,m.quests.size(),1);
            for(const auto& q:m.quests) {
                if(!valid_quest(q)) return {};
                put(b,q.id,8);put(b,q.task,8);put(b,q.revision,4);put(b,static_cast<std::uint8_t>(q.phase),1);
                put(b,q.objectives.size(),1);
                for(auto phase:q.objectives) put(b,static_cast<std::uint8_t>(phase),1);
            }
        } else if(m.kind==Kind::native_item) {
            if(m.id!=1 || !valid_native_item(m.native)) return {};
            put(b,m.native.token,8); put(b,m.native.identity,8); put(b,m.native.section,8);
            put(b,m.native.revision,4); b.push_back(static_cast<std::uint8_t>(m.native.location)); put(b,m.native.condition,2);
            for(auto x:m.native.position) put(b,static_cast<std::uint32_t>(x+100000000),4);
        }
    }
    return b.size()<=packet_limit(m.kind)?std::move(b):Bytes{};
}
std::optional<Message> decode(const std::uint8_t* d, std::size_t n) {
    if(d && n>=4 && journal_wire::kind(d[3]))return journal_wire::decode_packet(d,n);
    if(!d || n<4 || n>packet_limit(static_cast<Kind>(d[3])) || d[0]!='O' || d[1]!='X' || d[2]!=wire_version || !wire_kind(d[3]))
        return std::nullopt;
    Message m{static_cast<Kind>(d[3])};
    std::size_t i=4;
    bool read_ok=true;
    auto get=[&](unsigned count) -> std::uint64_t {
        if(count>8 || i>n || count>n-i) { read_ok=false; return 0; }
        std::uint64_t x=0;
        for(unsigned j=0;j<count;++j) x|=std::uint64_t(d[i++])<<(8*j);
        return x;
    };
    auto get_choice=[&]() {
        DialogueChoice c;
        c.sequence=static_cast<std::uint32_t>(get(4));c.generation=static_cast<std::uint32_t>(get(4));
        c.level=get(8);c.npc=get(8);c.dialogue=get(8);c.phrase=get(8);return c;
    };
    auto get_label=[&](std::string& out,std::size_t max) {
        const auto len=get(1);
        if(!read_ok || len>max || len>n-i) return false;
        out.assign(reinterpret_cast<const char*>(d+i),static_cast<std::size_t>(len));i+=len;return true;
    };
    if(m.kind==Kind::hello) {
        if(n<11) return std::nullopt;
        m.profile.game=static_cast<Game>(d[i++]);
        m.profile.protocol=static_cast<std::uint32_t>(get(4));
        for(auto* s:{&m.profile.adapter,&m.profile.manifest}) {
            if(i>=n) return std::nullopt;
            const auto len=d[i++];
            if(!len || len>128 || len>n-i) return std::nullopt;
            s->assign(reinterpret_cast<const char*>(d+i),len); i+=len;
        }
        if(i!=n || !profile_ok(m.profile)) return std::nullopt;
    } else {
        if(m.kind==Kind::agent_roster){
            if(n<agent_roster::header||(n-agent_roster::header)%agent_roster::width)return {};
        }else if(m.kind==Kind::ground_gate){
            if(n!=24)return {};
        }else if(m.kind==Kind::ground_report||m.kind==Kind::ground_snapshot){
            if(n<37 || (n-37)%24 || (n-37)/24>ground_loot::max_drops)return {};
        }else if(m.kind==Kind::environment){
            if(n<12+environment_payload_min||n>12+environment_payload_max)return {};
        }else if(m.kind==Kind::dialogue_observation){
            if(n<28||n>26+dialogue_name_max+dialogue_observed_text_max)return {};
        }else if(m.kind==Kind::identity_request||m.kind==Kind::identity) {
            if(n<21||n>69)return {};
        } else if(m.kind==Kind::pose) {
            if(n!=87&&n!=95&&n!=103)return {};
        } else if(m.kind==Kind::dialogue_offer) {
            if(n<42 || n>max_offer_packet) return std::nullopt;
        } else if(m.kind==Kind::dialogue_event) {
            if(n<73 || n>72+2*dialogue_label_max+dialogue_name_max) return std::nullopt;
        } else if(m.kind==Kind::reserve_snapshot) {
            if(n!=18)return {};
        } else if(m.kind==Kind::dialogue_request) {
            if(n!=52) return std::nullopt;
        } else if(m.kind==Kind::dialogue_invite) {
            if(n!=36) return std::nullopt;
        } else if(m.kind==Kind::dialogue_invite_reply) {
            if(n!=17) return std::nullopt;
        } else if(m.kind==Kind::dialogue_reply) {
            if(n!=21) return std::nullopt;
        } else if(m.kind==Kind::sync_command || m.kind==Kind::sync_reply) {
            if(n!=49)return std::nullopt;
        } else if(m.kind==Kind::rescue_command || m.kind==Kind::rescue_reply) {
            if(n!=12+rescue_payload_bytes)return {};
        } else if(m.kind==Kind::handoff_request || m.kind==Kind::handoff_event) {
            if(n!=12+handoff_wire::size)return std::nullopt;
        } else if(m.kind==Kind::agent_motion) {
            if(n<47 || (n-13)%34 || (n-13)/34>agent_motion_batch_size)return std::nullopt;
        } else if(m.kind==Kind::agent_batch) {
            if(n<65 || n>13+campaign_batch_size*116) return std::nullopt;
        } else if(m.kind==Kind::quest_batch) {
            if(n<35 || n>13+campaign_quest_batch_size*(22+max_campaign_objectives)) return std::nullopt;
        } else if(m.kind==Kind::contents_snapshot) {
            if(n<25 || (n-25)%10 || (n-25)/10>24) return std::nullopt;
        } else if(n!=(m.kind==Kind::action?17u:m.kind==Kind::interact?29u:m.kind==Kind::world_snapshot?26u:m.kind==Kind::item_transfer?37u:m.kind==Kind::item_snapshot?41u:m.kind==Kind::native_item?55u:12u)) return std::nullopt;
        m.id=get(8);
        if(!m.id || (m.kind==Kind::welcome && m.id==1) || (m.kind==Kind::reject && m.id!=1)) return std::nullopt;
        if(m.kind==Kind::agent_roster){
            if(m.id!=1)return {};
            auto& f=m.agent_roster;f.level=get(8);f.epoch=std::uint32_t(get(4));f.revision=std::uint32_t(get(4));
            const auto complete=get(1),count=get(2);if(complete>1||count>max_campaign_agents||count!=(n-agent_roster::header)/agent_roster::width)return {};
            f.complete=complete!=0;f.rows.reserve(std::size_t(count));
            for(unsigned j=0;j<count;++j){const auto row=packed_agent_life::decode(std::uint32_t(get(agent_roster::width)));if(!row)return {};f.rows.push_back(*row);}
            if(!agent_roster::valid(f))return {};
        }else if(m.kind==Kind::ground_gate){
            auto& f=m.ground;f.level=get(8);f.generation=std::uint32_t(get(4));
            if(m.id!=1||!f.level||!f.generation)return {};
        }else if(m.kind==Kind::ground_report||m.kind==Kind::ground_snapshot){
            auto& f=m.ground;f.level=get(8);f.generation=std::uint32_t(get(4));f.revision=std::uint32_t(get(4));f.owner=get(8);
            const auto count=get(1);
            if(count!=(n-37)/24)return {};
            f.drops.resize(static_cast<std::size_t>(count));
            for(auto& d:f.drops){
                d.token=std::uint32_t(get(4));d.section=get(8);
                for(auto& x:d.position){const auto v=get(4);if(v>200000000)return {};x=std::int32_t(v)-100000000;}
            }
            if(!ground_loot::valid(f)||(m.kind==Kind::ground_report?(m.id==1||m.id!=f.owner):m.id!=1))return {};
        }else if(m.kind==Kind::environment){
            if(m.id!=1||!decode_environment(d+i,n-i,m.environment))return {};
            i=n;
        }else if(m.kind==Kind::dialogue_observation){
            if(!read_dialogue_observation(m.observation,get,get_label))return {};
        }else if(m.kind==Kind::reserve_snapshot){
            if(m.id!=1)return {};
            for(auto& v:m.reserve_counts.general)v=static_cast<std::uint8_t>(get(1));
            for(auto& v:m.reserve_counts.task)v=static_cast<std::uint8_t>(get(1));
            if(!reserve::valid(m.reserve_counts))return {};
        }else if(m.kind==Kind::pose) {
            m.pose.sequence=static_cast<std::uint32_t>(get(4));
            for(auto& x:m.pose.position) { auto v=get(4); if(v>200000000) return std::nullopt; x=static_cast<std::int32_t>(v)-100000000; }
            for(auto& x:m.pose.look) { auto v=get(2); if(v>2000) return std::nullopt; x=static_cast<std::int32_t>(v)-1000; }
            m.pose.moving=static_cast<std::uint8_t>(get(1));
            const auto yaw=get(2); if(yaw>36000) return std::nullopt;
            m.pose.body_yaw=static_cast<std::int16_t>(static_cast<int>(yaw)-18000);
            m.pose.motion=static_cast<Motion>(get(1));
            m.pose.direction=static_cast<Direction>(get(1));
            m.pose.appearance=get(8);
            for(auto& slot:m.pose.equipment) slot=get(8);
            m.pose.health=static_cast<std::uint16_t>(get(2));m.pose.capture_ms=static_cast<std::uint32_t>(get(4));
            auto& d=m.pose.detail;const auto state=get(1),slots=get(1);
            if(state>31||slots>31)return {};
            d.outfit=static_cast<OutfitState>(state&3);d.addons_known=bool(state&4);d.detector_active=bool(state&8);d.torch_on=bool(state&16);
            d.addons=std::uint8_t(slots&7);
            if(slots&8){d.detector=get(8);if(!d.detector)return {};}
            if(slots&16){d.torch=get(8);if(!d.torch)return {};}
            if(!valid_pose(m.pose)) return std::nullopt;
        }else if(m.kind==Kind::identity_request||m.kind==Kind::identity){
            m.identity.faction=get(8);if((m.kind==Kind::identity_request&&m.id==1)||!get_label(m.identity.nickname,48)||!valid_party_identity(m.identity))return {};
        } else if(m.kind==Kind::action) {
            m.action.sequence=static_cast<std::uint32_t>(get(4));
            m.action.motion=static_cast<Motion>(get(1));
            if(!valid_action(m.action)) return std::nullopt;
        } else if(m.kind==Kind::interact) {
            m.interaction.sequence=static_cast<std::uint32_t>(get(4)); m.interaction.object=get(8);
            m.interaction.revision=static_cast<std::uint32_t>(get(4)); m.interaction.action=static_cast<ObjectAction>(get(1));
            if(!valid_interaction(m.interaction)) return std::nullopt;
        } else if(m.kind==Kind::world_snapshot) {
            m.world.object=get(8); m.world.state.revision=static_cast<std::uint32_t>(get(4));
            m.world.state.kind=static_cast<ObjectKind>(get(1)); const auto flags=get(1);
            if(flags>3 || m.id!=1 || !valid_snapshot(m.world)) return std::nullopt;
            m.world.state.open=(flags&1)!=0; m.world.state.locked=(flags&2)!=0;
        } else if(m.kind==Kind::item_transfer) {
            m.transfer.sequence=static_cast<std::uint32_t>(get(4)); m.transfer.item=get(8);
            m.transfer.revision=static_cast<std::uint32_t>(get(4));
            m.transfer.destination.kind=static_cast<OwnerKind>(get(1)); m.transfer.destination.id=get(8);
            if(!valid_transfer(m.transfer)) return std::nullopt;
        } else if(m.kind==Kind::item_snapshot) {
            m.item.item=get(8); m.item.section=get(8); m.item.revision=static_cast<std::uint32_t>(get(4));
            m.item.owner.kind=static_cast<OwnerKind>(get(1)); m.item.owner.id=get(8);
            if(m.id!=1 || !valid_item(m.item)) return std::nullopt;
        } else if(m.kind==Kind::contents_snapshot) {
            m.contents.container=get(8); m.contents.revision=static_cast<std::uint32_t>(get(4));
            const auto count=get(1);
            if(count!=(n-25)/10) return std::nullopt;
            for(unsigned k=0;k<count;++k) m.contents.sections.push_back({get(8),static_cast<std::uint16_t>(get(2))});
            if(m.id!=1 || !valid_contents(m.contents)) return std::nullopt;
        } else if(m.kind==Kind::dialogue_offer) {
            auto& o=m.offer;o.generation=static_cast<std::uint32_t>(get(4));o.level=get(8);o.npc=get(8);o.dialogue=get(8);
            if(m.id!=1 || !get_label(o.npc_label,dialogue_name_max)) return std::nullopt;
            const auto count=get(1);if(count>dialogue_options_max) return std::nullopt;
            for(unsigned j=0;j<count;++j) {
                DialogueOption x;x.phrase=get(8);if(!get_label(x.label,dialogue_label_max))return std::nullopt;
                o.options.push_back(std::move(x));
            }
            if(!valid_dialogue_offer(o)) return std::nullopt;
        } else if(m.kind==Kind::dialogue_request) {
            m.choice=get_choice();if(m.id==1 || !valid_dialogue_choice(m.choice)) return std::nullopt;
        } else if(m.kind==Kind::dialogue_invite) {
            auto& v=m.invite;v.sequence=static_cast<std::uint32_t>(get(4));v.level=get(8);v.npc=get(8);v.generation=static_cast<std::uint32_t>(get(4));
            if(m.id==1 || !v.sequence || !v.level || !v.npc) return std::nullopt;
        } else if(m.kind==Kind::dialogue_invite_reply) {
            auto& v=m.invite_reply;v.sequence=static_cast<std::uint32_t>(get(4));v.result=static_cast<DialogueResult>(get(1));
            if(m.id==1 || !v.sequence || v.result<DialogueResult::accepted || v.result>DialogueResult::duplicate) return std::nullopt;
        } else if(m.kind==Kind::dialogue_reply) {
            m.reply.sequence=static_cast<std::uint32_t>(get(4));m.reply.generation=static_cast<std::uint32_t>(get(4));
            m.reply.result=static_cast<DialogueResult>(get(1));if(m.id==1 || !valid_dialogue_reply(m.reply)) return std::nullopt;
        } else if(m.kind==Kind::dialogue_event) {
            auto& ev=m.event;ev.speaker=get(8);ev.choice=get_choice();ev.task=get(8);
            if(m.id!=1 || !get_label(ev.label,dialogue_label_max) || !get_label(ev.npc_label,dialogue_name_max)) return std::nullopt;
            ev.card.change=static_cast<TaskChange>(get(1));
            if(!get_label(ev.card.title,dialogue_label_max) || !valid_dialogue_event(ev)) return std::nullopt;
        } else if(m.kind==Kind::rescue_command || m.kind==Kind::rescue_reply) {
            const bool command=m.kind==Kind::rescue_command;
            if(command!=(m.id==1)||!read_rescue(command,m.rescue,get))return {};
        } else if(m.kind==Kind::sync_command || m.kind==Kind::sync_reply) {
            if(!sync_decode(d+i,n-i,m.kind==Kind::sync_command,m.id,m.sync))return std::nullopt;
            i=n;
        } else if(m.kind==Kind::handoff_request || m.kind==Kind::handoff_event) {
            m.handoff=handoff_wire::read(get);if(!handoff_wire::valid(m.kind==Kind::handoff_event,m.id,m.handoff))return std::nullopt;
        } else if(m.kind==Kind::agent_motion) {
            const auto count=get(1);if(m.id!=1 || count!=(n-13)/34)return std::nullopt;
            for(unsigned j=0;j<count;++j){AgentMotion x;x.id=get(8);x.revision=std::uint32_t(get(4));x.baseline=std::uint32_t(get(4));x.stamp=std::uint32_t(get(4));
                for(auto& v:x.position){const auto u=get(4);if(u>200000000)return std::nullopt;v=std::int32_t(u)-100000000;}
                const auto yaw=get(2);if(yaw>36000)return std::nullopt;x.yaw=std::int16_t(int(yaw)-18000);if(!valid_agent_motion(x))return std::nullopt;
                for(const auto& old:m.motions)if(old.id==x.id)return std::nullopt;
                m.motions.push_back(x);
            }
        } else if(m.kind==Kind::agent_batch) {
            const auto count=get(1);
            if(m.id!=1 || !count || count>campaign_batch_size) return std::nullopt;
            for(unsigned j=0;j<count;++j) {
                AgentState a;
                a.id=get(8);a.section=get(8);a.level=get(8);a.revision=static_cast<std::uint32_t>(get(4));
                a.kind=static_cast<AgentKind>(get(1));a.life=static_cast<AgentLife>(get(1));
                for(auto& x:a.position) {const auto v=get(4);if(v>200000000)return std::nullopt;x=static_cast<std::int32_t>(v)-100000000;}
                const auto yaw=get(2);if(yaw>36000) return std::nullopt;
                a.yaw=static_cast<std::int16_t>(static_cast<int>(yaw)-18000);a.health=static_cast<std::uint16_t>(get(2));a.story=static_cast<std::uint32_t>(get(4));
                auto hostile=get(1); if(hostile>1) return std::nullopt;a.hostile_to_host=hostile!=0;
                if(!get_label(a.name,64) || !valid_agent(a)) return std::nullopt;
                m.agents.push_back(a);
            }
            if(!unique_rows(m.agents)) return std::nullopt;
        } else if(m.kind==Kind::quest_batch) {
            const auto count=get(1);
            if(m.id!=1 || !count || count>campaign_quest_batch_size) return std::nullopt;
            for(unsigned j=0;j<count;++j) {
                if(n-i<22) return std::nullopt;
                QuestState q; q.id=get(8);q.task=get(8);q.revision=static_cast<std::uint32_t>(get(4));
                q.phase=static_cast<QuestPhase>(get(1));
                const auto objectives=get(1);if(objectives>max_campaign_objectives || objectives>n-i) return std::nullopt;
                for(unsigned o=0;o<objectives;++o) q.objectives.push_back(static_cast<QuestPhase>(get(1)));
                if(!valid_quest(q)) return std::nullopt;
                m.quests.push_back(std::move(q));
            }
            if(!unique_rows(m.quests)) return std::nullopt;
        } else if(m.kind==Kind::native_item) {
            m.native.token=get(8); m.native.identity=get(8); m.native.section=get(8);
            m.native.revision=static_cast<std::uint32_t>(get(4));
            m.native.location=static_cast<NativeLocation>(get(1)); m.native.condition=static_cast<std::uint16_t>(get(2));
            for(auto& x:m.native.position) { auto v=get(4); if(v>200000000) return std::nullopt; x=static_cast<std::int32_t>(v)-100000000; }
            if(m.id!=1 || !valid_native_item(m.native)) return std::nullopt;
        }
    }
    if(!read_ok || i!=n) return std::nullopt;
    return m;
}
}
