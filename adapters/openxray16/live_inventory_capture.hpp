#pragma once
#include "guest_story_scope.hpp"
#include "personal_checkpoint_native.hpp"
#include "dropin_local_files.hpp"
#include "oxrmp/personal_apply.hpp"
#include "live_inventory_events.hpp"
#include <map>
#include <set>
namespace oxrmp::live_inventory {
// This is an owner-thread read/stage contract for a FUTURE registered guest.
// A prepared actor/CSE or an arbitrary client item list cannot satisfy it.
// A physical child birth belongs to the actual active native owner; these
// identities never leave this process or enter the persisted profile.
using Place=personal_apply::Place;
struct Child {std::uint16_t logical{},id{};lifetime::Mark birth;const void* object{};const void* entity{};};
struct Map {lifetime::Mark actor;std::vector<Child> children;};
struct Row {std::uint16_t id{};personal::Kind kind{};Place place{};std::uint16_t units{},condition{};std::uint8_t rounds{};const void* object{};const void* entity{};};
inline bool same_binding(const personal::Binding& a,const personal::Binding& b){return a.manifest()==b.manifest()&&a.campaign()==b.campaign()&&a.player()==b.player();}
inline bool same_profile(const Profile& a,const Profile& b){return a.game==b.game&&a.adapter==b.adapter&&a.manifest==b.manifest&&a.protocol==b.protocol;}
inline bool same_scope(const guest_story::Scope& a,const guest_story::Scope& b){
    return a.role==b.role&&same_profile(a.profile,b.profile)&&a.world==b.world&&same_binding(a.member,b.member)&&a.story_player==b.story_player&&
        a.session==b.session&&a.generation==b.generation&&a.peer==b.peer&&a.native_actor==b.native_actor&&a.native_client==b.native_client&&
        a.scene_life.same(b.scene_life)&&a.actor_life.same(b.actor_life)&&a.owner_life.same(b.owner_life)&&a.lease_life.same(b.lease_life)&&
        a.scene==b.scene&&a.actor==b.actor&&a.object==b.object&&a.info_owner==b.info_owner&&a.inventory==b.inventory&&a.native_owner==b.native_owner;
}
inline bool same_map(const Map& a,const Map& b){
    if(!a.actor.alive()||!a.actor.same(b.actor)||a.children.size()!=b.children.size()||a.children.size()>personal::capacity)return false;
    for(const auto& row:a.children){
        unsigned hits=0;
        for(const auto& other:b.children){
            if(row.logical==other.logical&&row.id==other.id&&row.birth.alive()&&row.birth.same(other.birth)&&row.object==other.object&&row.entity==other.entity)++hits;
        }
        if(hits!=1)return false;
    }
    return true;
}
inline bool host(const guest_story::Scope& s){return s.role==guest_story::Role::host_participant&&guest_story::valid(s);}
// Preserve logical per-profile IDs, notably a stack of native physical
// units mapped to one logical stack. Never renumber from ephemeral stock IDs.
// Every mapped child must appear exactly once in the actual complete audit.
inline std::optional<personal::State> assemble(const guest_story::Scope& scope,const Map& map,const std::vector<Row>& rows,std::uint16_t health){
    try{
        if(!host(scope)||!map.actor.same(scope.actor_life)||!map.actor.alive()||rows.size()!=map.children.size()||rows.size()>personal::capacity)return {};
        std::set<std::uint16_t> native_ids;std::set<const void*> objects,entities;std::map<std::uint16_t,personal::Item> items;
        personal::State out;out.health=health;
        for(std::size_t n=0;n<map.children.size();++n){
            const auto& c=map.children[n];
            if(!c.logical||!c.id||c.id==UINT16_MAX||c.id==scope.native_actor||!c.birth.alive()||c.birth.same(scope.actor_life)||
               c.birth.same(scope.owner_life)||c.birth.same(scope.scene_life)||c.birth.same(scope.lease_life)||!c.object||!c.entity||
               c.object==scope.object||c.entity==scope.actor||!native_ids.insert(c.id).second||!objects.insert(c.object).second||!entities.insert(c.entity).second)return {};
            for(std::size_t j=0;j<n;++j)if(c.birth.same(map.children[j].birth))return {};
            const Row* found=nullptr;for(const auto& row:rows)if(row.id==c.id){if(found)return {};found=&row;}
            if(!found||found->object!=c.object||found->entity!=c.entity||!found->units)return {};
            const auto& r=*found;const bool single=r.kind==personal::Kind::pm||r.kind==personal::Kind::jacket||r.kind==personal::Kind::echo;
            if((single&&r.units!=1)||(!single&&r.condition!=1000)||r.rounds>(r.kind==personal::Kind::pm?8u:0u))return {};
            auto [it,inserted]=items.emplace(c.logical,personal::Item{c.logical,r.kind,r.units,r.condition,r.rounds});
            if(!inserted){auto& old=it->second;if(single||r.place!=Place::ruck||old.kind!=r.kind||old.condition!=r.condition||old.rounds!=r.rounds||
                unsigned(old.count)+r.units>4096)return {};
                old.count=static_cast<std::uint16_t>(old.count+r.units);
            }
            switch(r.place){
            case Place::ruck:break;
            case Place::hand:if(out.hand||!inserted||r.kind!=personal::Kind::pm)return {};out.hand=c.logical;break;
            case Place::outfit:if(out.outfit||!inserted||r.kind!=personal::Kind::jacket)return {};out.outfit=c.logical;break;
            case Place::detector:if(out.detector||!inserted||r.kind!=personal::Kind::echo)return {};out.detector=c.logical;break;
            default:return {};
            }
        }
        for(const auto& it:items)out.items.push_back(it.second);
        if(!personal::valid(out)||!host(scope)||!map.actor.alive())return {};
        for(const auto& c:map.children)if(!c.birth.alive())return {};
        return out;
    }catch(...){return {};}
}
struct Source {Profile profile;personal::Guid campaign;personal::CheckpointKey key;personal::Binding member;std::uint32_t expected_revision{};personal::State state;};
inline bool source_for(const Source& source,const guest_story::Scope& s){return host(s)&&same_profile(source.profile,s.profile)&&source.campaign==s.member.campaign()&&
    same_binding(source.member,s.member)&&source.expected_revision&&source.key.level==campaign_level_id(s.profile.adapter)&&personal::valid(source.state);}
// Current admitted-role Book supports exactly one participant. Refuse an
// existing larger group here: never truncate the other members or seed a
// missing record. New durable first enrollment is a DIFFERENT provider.
inline std::optional<Source> load_single(const personal::Store& store,const guest_story::Scope& s,personal::CheckpointKey key){
    try{if(!host(s)||key.level!=campaign_level_id(s.profile.adapter))return {};
        auto group=store.load_checkpoint(s.profile,s.member.campaign(),key);
        if(group.status!=personal::Status::restored||group.members.size()!=1)return {};
        auto& m=group.members.front();Source out{s.profile,s.member.campaign(),key,m.key,m.expected_revision,std::move(m.state)};
        return source_for(out,s)?std::optional<Source>(std::move(out)):std::nullopt;
    }catch(...){return {};}
}
inline bool exact_restored(const Source& source,const guest_story::Scope& scope,const personal::State& audited){return source_for(source,scope)&&audited==source.state;}
// Data only for the existing native checkpoint Gate, AFTER actual current
// live native capture under the new owner's freeze and before retirement.
// Never update the individual profile or publish a sidecar by this helper.
inline std::optional<personal_checkpoint_native::Capture> captured_single(const Source& source,const guest_story::Scope& scope,const personal::State& audited){
    if(!source_for(source,scope)||!personal::valid(audited)||!personal::retains_wound_knowledge(source.state,audited)||!personal::retains_condition_knowledge(source.state,audited)||!personal::retains_metabolism_knowledge(source.state,audited))return {};
    return personal_checkpoint_native::Capture{personal_checkpoint_native::CaptureState::captured,scope.profile,scope.member.campaign(),{{scope.member,source.expected_revision,audited}}};
}
}
