#pragma once
#include "live_inventory_capture.hpp"
#include <array>
#include <cmath>
#include <memory>
#include <iterator>
#include <thread>
namespace oxrmp::native_item_move {
// No raw packet/GE ownership replay. Only a trusted actual host owner may
// issue a serial; physical take/drop need a separate native world transaction.
enum class Op{take,drop,transfer};
enum class Status{prepared,host_committed,waiting_replica,denied,unsupported_physics,replayed,fenced,rolled_back};
class OneUse final{
    const std::thread::id thread_=std::this_thread::get_id();std::uint64_t last_{};bool fenced_{};
public:
    Status begin(std::uint64_t serial,Op op)noexcept{
        if(thread_!=std::this_thread::get_id()||fenced_)return Status::fenced;
        if(!serial||serial<=last_)return Status::replayed;
        last_=serial; // consume before preflight, even for a refusal
        if(op==Op::take||op==Op::drop)return Status::unsupported_physics;
        return op==Op::transfer?Status::prepared:Status::denied;
    }
    void fence()noexcept{if(thread_==std::this_thread::get_id())fenced_=true;}
};
// A host-native commit is not a remote apply receipt. Until both actual
// replica owners confirm the exact revision, do not issue another mutation
// or publish a checkpoint. Actual network/apply provider remains separate.
class ReplicaGate final{
    std::uint64_t pending_{};bool failed_{};
public:
    bool idle()const noexcept{return !pending_&&!failed_;}
    bool waiting()const noexcept{return pending_&&!failed_;}
    bool stage(std::uint64_t serial)noexcept{if(!idle()||!serial)return false;pending_=serial;return true;}
    bool matches(std::uint64_t serial)const noexcept{return waiting()&&serial==pending_;}
    bool confirm(std::uint64_t serial)noexcept{if(!matches(serial))return false;pending_=0;return true;}
    void fence()noexcept{failed_=true;}
};
inline bool pair(const guest_story::Scope& a,const guest_story::Scope& b){
    if(!live_inventory::host(a)||!live_inventory::host(b)||!live_inventory::same_profile(a.profile,b.profile)||!(a.world==b.world)||
       a.member.campaign()!=b.member.campaign()||a.member.player()==b.member.player()||a.story_player!=b.story_player||
       a.session!=b.session||a.generation!=b.generation||a.scene!=b.scene||!a.scene_life.same(b.scene_life)||a.peer==b.peer||
       a.native_actor==b.native_actor||a.native_client==b.native_client||a.actor==b.actor||a.object==b.object||a.info_owner==b.info_owner||
       a.inventory==b.inventory||a.native_owner==b.native_owner)return false;
    for(const auto& x:{a.actor_life,a.owner_life,a.lease_life})for(const auto& y:{b.actor_life,b.owner_life,b.lease_life})if(x.same(y))return false;
    return true;
}

struct Plan {live_inventory::Map from,to;personal::State from_state,to_state;live_inventory::Child moved;};
// Closed first native operation: an ordinary already-carried one-unit medkit
// in ruck. More kinds need exact native invariant providers; not a new catalog.
inline std::optional<Plan> plan(const guest_story::Scope& from,const guest_story::Scope& to,const live_inventory::Map& a,const live_inventory::Map& b,
    const personal::State& a_state,const personal::State& b_state,std::uint16_t native_id){
    try{
        if(!pair(from,to)||!a.actor.same(from.actor_life)||!b.actor.same(to.actor_life)||!a.actor.alive()||!b.actor.alive()||
           !personal::valid(a_state)||!personal::valid(b_state)||a.children.empty()||a.children.size()>personal::capacity||b.children.size()>=personal::capacity||
           b_state.items.size()>=personal::capacity)return {};
        std::set<std::uint16_t> ids;std::set<const void*> objects,entities;std::vector<lifetime::Mark> marks;
        const live_inventory::Child* wanted=nullptr;
        for(const auto* map:{&a,&b}){
            const auto& state=map==&a?a_state:b_state;
            for(const auto& child:map->children){
                if(!child.logical||!child.id||child.id==UINT16_MAX||child.id==from.native_actor||child.id==to.native_actor||!child.birth.alive()||!child.object||!child.entity||
                   !ids.insert(child.id).second||!objects.insert(child.object).second||!entities.insert(child.entity).second)return {};
                for(const auto& old:marks)if(old.same(child.birth))return {};
                for(const auto& mark:{from.scene_life,from.actor_life,from.owner_life,from.lease_life,to.actor_life,to.owner_life,to.lease_life})if(mark.same(child.birth))return {};
                marks.push_back(child.birth);
                if(std::none_of(state.items.begin(),state.items.end(),[&](const auto& item){return item.id==child.logical;}))return {};
                if(map==&a&&child.id==native_id)wanted=&child;
            }
            for(const auto& item:state.items)if(std::none_of(map->children.begin(),map->children.end(),[&](const auto& child){return child.logical==item.id;}))return {};
        }
        if(!wanted)return {};
        auto item=std::find_if(a_state.items.begin(),a_state.items.end(),[&](const auto& row){return row.id==wanted->logical;});
        if(item==a_state.items.end()||item->kind!=personal::Kind::medkit||item->condition!=1000||item->rounds||
           item->id==a_state.hand||item->id==a_state.outfit||item->id==a_state.detector||
           std::count_if(a.children.begin(),a.children.end(),[&](const auto& child){return child.logical==item->id;})!=item->count)return {};
        const auto logical=b_state.items.empty()?1u:unsigned(b_state.items.back().id)+1u;if(logical>=UINT16_MAX)return {};
        Plan result{a,b,a_state,b_state,*wanted};
        result.from.children.erase(std::find_if(result.from.children.begin(),result.from.children.end(),[&](const auto& child){return child.id==native_id;}));
        auto old=std::find_if(result.from_state.items.begin(),result.from_state.items.end(),[&](const auto& row){return row.id==wanted->logical;});
        if(!--old->count)result.from_state.items.erase(old);
        result.moved.logical=static_cast<std::uint16_t>(logical);result.to.children.push_back(result.moved);
        result.to_state.items.push_back({result.moved.logical,personal::Kind::medkit,1,1000,0});
        if(!personal::valid(result.from_state)||!personal::valid(result.to_state)||!pair(from,to)||!wanted->birth.alive())return {};
        return result;
    }catch(...){return {};}
}
// Actual native fields transaction core. The native friend adapter supplies
// genuine CInventory lists, CGameObject parent and CSE parent/owner fields.
// This type has no game/network callback, allocation or virtual dispatch
// after commit starts. It is not by itself authority to mutate those fields.
template<class BagVector,class ChildVector,class Inventory,class Parent,class Client,class Item>
class NativeFields final{
public:
    struct Refs {
        BagVector& from_all;BagVector& from_ruck;BagVector& to_all;BagVector& to_ruck;
        ChildVector& from_children;ChildVector& to_children;Item* item;std::uint16_t id;
        Inventory*& inventory;Inventory* from_inventory;Inventory* to_inventory;
        Parent*& parent;Parent* from_parent;Parent* to_parent;std::uint16_t& entity_parent;std::uint16_t from_id,to_id;
        Client*& owner;Client* from_owner;Client* to_owner;
        float& from_weight;float& to_weight;float from_next_weight,to_next_weight;
        std::uint32_t& from_frame;std::uint32_t& to_frame;std::uint32_t next_frame;
    };
private:
    enum class Phase{prepared,committed,reverted};Phase phase_=Phase::prepared;
    const Refs r_;
    std::array<BagVector*,4> bags_;std::array<ChildVector*,2> children_;
    std::array<BagVector,4> old_bags_,next_bags_,expected_bags_;
    std::array<ChildVector,2> old_children_,next_children_,expected_children_;
    float old_a_,old_b_;std::uint32_t old_af_,old_bf_;
    template<class V,class T>static bool once(const V& v,T item){return std::count(v.begin(),v.end(),item)==1;}
    template<class V,class T>static bool absent(const V& v,T item){return std::find(v.begin(),v.end(),item)==v.end();}
    template<class V>static bool unique(const V& v){for(auto i=v.begin();i!=v.end();++i)if(std::find(std::next(i),v.end(),*i)!=v.end())return false;return true;}
    template<class V,class T>static void erase(V& v,T item){v.erase(std::find(v.begin(),v.end(),item));}
    bool values(bool after)const noexcept{
        if(r_.inventory!=(after?r_.to_inventory:r_.from_inventory)||r_.parent!=(after?r_.to_parent:r_.from_parent)||
           r_.entity_parent!=(after?r_.to_id:r_.from_id)||r_.owner!=(after?r_.to_owner:r_.from_owner)||
           r_.from_weight!=(after?r_.from_next_weight:old_a_)||r_.to_weight!=(after?r_.to_next_weight:old_b_)||
           r_.from_frame!=(after?r_.next_frame:old_af_)||r_.to_frame!=(after?r_.next_frame:old_bf_))return false;
        for(std::size_t n=0;n<bags_.size();++n)if(*bags_[n]!=(after?expected_bags_[n]:old_bags_[n]))return false;
        for(std::size_t n=0;n<children_.size();++n)if(*children_[n]!=(after?expected_children_[n]:old_children_[n]))return false;
        return true;
    }
    void swap_fields(bool after)noexcept{
        static_assert(noexcept(std::declval<BagVector&>().swap(std::declval<BagVector&>())),"native bag swap must not throw");
        static_assert(noexcept(std::declval<ChildVector&>().swap(std::declval<ChildVector&>())),"native child swap must not throw");
        for(std::size_t n=0;n<bags_.size();++n)bags_[n]->swap(next_bags_[n]);
        for(std::size_t n=0;n<children_.size();++n)children_[n]->swap(next_children_[n]);
        r_.inventory=after?r_.to_inventory:r_.from_inventory;r_.parent=after?r_.to_parent:r_.from_parent;
        r_.entity_parent=after?r_.to_id:r_.from_id;r_.owner=after?r_.to_owner:r_.from_owner;
        r_.from_weight=after?r_.from_next_weight:old_a_;r_.to_weight=after?r_.to_next_weight:old_b_;
        r_.from_frame=after?r_.next_frame:old_af_;r_.to_frame=after?r_.next_frame:old_bf_;
    }
    explicit NativeFields(Refs r):r_(r),bags_{{&r.from_all,&r.from_ruck,&r.to_all,&r.to_ruck}},children_{{&r.from_children,&r.to_children}},
        old_bags_{{r.from_all,r.from_ruck,r.to_all,r.to_ruck}},next_bags_(old_bags_),old_children_{{r.from_children,r.to_children}},next_children_(old_children_),
        old_a_(r.from_weight),old_b_(r.to_weight),old_af_(r.from_frame),old_bf_(r.to_frame){
        erase(next_bags_[0],r.item);erase(next_bags_[1],r.item);next_bags_[2].push_back(r.item);next_bags_[3].push_back(r.item);
        erase(next_children_[0],r.id);next_children_[1].push_back(r.id);expected_bags_=next_bags_;expected_children_=next_children_;
    }
public:
    NativeFields(const NativeFields&)=delete;NativeFields& operator=(const NativeFields&)=delete;
    static std::unique_ptr<NativeFields> prepare(Refs r)noexcept{
        try{
            const std::array<const BagVector*,4> bags{{&r.from_all,&r.from_ruck,&r.to_all,&r.to_ruck}};
            for(std::size_t n=0;n<bags.size();++n){if(bags[n]->size()>personal::capacity||!unique(*bags[n]))return {};
                for(std::size_t j=0;j<n;++j)if(bags[n]==bags[j])return {};}
            if(!r.item||!r.id||r.id==UINT16_MAX||!r.from_id||!r.to_id||r.from_id==r.to_id||r.from_id==UINT16_MAX||r.to_id==UINT16_MAX||
               !r.from_inventory||!r.to_inventory||r.from_inventory==r.to_inventory||!r.from_parent||!r.to_parent||r.from_parent==r.to_parent||
               !r.from_owner||!r.to_owner||r.from_owner==r.to_owner||r.inventory!=r.from_inventory||r.parent!=r.from_parent||
               r.entity_parent!=r.from_id||r.owner!=r.from_owner||&r.from_weight==&r.to_weight||&r.from_frame==&r.to_frame||&r.from_children==&r.to_children||!unique(r.from_children)||!unique(r.to_children)||
               r.from_children.size()!=r.from_all.size()||r.to_children.size()!=r.to_all.size()||r.to_all.size()>=personal::capacity||
               !once(r.from_all,r.item)||!once(r.from_ruck,r.item)||!absent(r.to_all,r.item)||!absent(r.to_ruck,r.item)||
               !once(r.from_children,r.id)||!absent(r.to_children,r.id))return {};
            for(float w:{r.from_weight,r.to_weight,r.from_next_weight,r.to_next_weight})if(!std::isfinite(w)||w<0.f)return {};
            for(auto* item:r.from_all)if(!item||!absent(r.to_all,item))return {};
            for(auto* item:r.to_all)if(!item)return {};
            for(auto* item:r.from_ruck)if(!item||!once(r.from_all,item))return {};
            for(auto* item:r.to_ruck)if(!item||!once(r.to_all,item))return {};
            return std::unique_ptr<NativeFields>(new NativeFields(r));
        }catch(...){return {};}
    }
    bool before()const noexcept{return phase_==Phase::prepared&&values(false);}
    bool after()const noexcept{return phase_==Phase::committed&&values(true);}
    bool commit()noexcept{if(!before())return false;swap_fields(true);phase_=Phase::committed;return true;}
    bool rollback()noexcept{if(!after())return false;swap_fields(false);phase_=Phase::reverted;return true;}
};
}
