#pragma once
#include "oxrmp/npc_scene.hpp"
#include <array>
#include <chrono>
#include <map>
#include <optional>
#include <string>
#include <string_view>

namespace oxrmp::npc_scene {
// Every owner update visits every presentation lane exactly once, sharing
// the existing two actual model creations. Rotation keeps a continuously
// changing prop/ground/corpse stream from permanently starving living NPCs,
// and equally keeps a dense living roster from starving new player bodies.
enum class RenderLane:std::uint8_t {host,companions,corpse,dying,ground,props,living};
constexpr std::array<RenderLane,7> render_lanes{RenderLane::host,RenderLane::companions,RenderLane::corpse,
    RenderLane::dying,RenderLane::ground,RenderLane::props,RenderLane::living};
class RenderSchedule final {
    std::size_t next_{};std::optional<std::uint32_t> current_;
    std::array<RenderLane,render_lanes.size()> order_=render_lanes;
    unsigned created_{};
public:
    // Withdrawal resets priority for the next new actual Device frame,
    // never refunds its already spent model creation opportunities.
    void reset()noexcept{next_=0;}
    const std::array<RenderLane,render_lanes.size()>& frame(std::uint32_t device_frame)noexcept{
        if(current_&&*current_==device_frame)return order_;
        current_=device_frame;created_=0;
        for(std::size_t i=0;i<order_.size();++i)order_[i]=render_lanes[(next_+i)%order_.size()];
        next_=(next_+1)%order_.size();return order_;
    }
    unsigned& created()noexcept{return created_;}
};
// Pure local resource inventory policy; the native caller alone enumerates
// its actually mounted VFS. A partial/failed listing is not a permanent
// catalog, and no prefix is exposed until both stock roots are complete.
class LocalModelCatalog final {
    using Clock=std::chrono::steady_clock;
    std::map<std::uint64_t,std::string> files_;
    Clock::time_point retry_{};bool built_{};
    static constexpr std::array<const char*,2> roots{"actors\\","monsters\\"};
    static bool ogf(std::string_view leaf){
        if(leaf.size()<5)return false;
        const auto lower=[](char c){return c>='A'&&c<='Z'?char(c-'A'+'a'):c;};
        return leaf[leaf.size()-4]=='.'&&lower(leaf[leaf.size()-3])=='o'&&lower(leaf[leaf.size()-2])=='g'&&lower(leaf.back())=='f';
    }
public:
    static constexpr std::size_t max_entries_per_root=8192;
    void clear(){files_.clear();retry_={};built_=false;}
    bool built()const noexcept{return built_;}
    // Scan(root, offer) returns true only after a complete current local
    // listing. offer(name) is bounded; a false return must abort the scan.
    template<class Scan>std::string get(std::uint64_t id,Clock::time_point now,Scan scan){
        if(!id)return {};
        if(built_){const auto it=files_.find(id);if(it!=files_.end())return it->second;}
        // A missing model may have just become available. One shared retry
        // timer avoids rescanning for every NPC and for every render frame.
        if(now<retry_)return {};
        built_=false;files_.clear();retry_=now+std::chrono::seconds(2);
        try{
            std::map<std::uint64_t,std::string> staged;
            for(const auto* root:roots){
                std::size_t count=0;bool rejected=false;
                const bool complete=scan(root,[&](std::string_view leaf){
                    if(++count>max_entries_per_root){rejected=true;return false;}
                    if(!ogf(leaf)||leaf.size()>160-std::string_view(root).size())return true;
                    const auto name=model(std::string(root)+std::string(leaf));if(name.empty())return true;
                    const auto h=model_id(name);if(!h)return true;
                    auto i=staged.emplace(h,name);
                    if(!i.second&&i.first->second!=name)i.first->second.clear(); // ambiguous local hash never revived
                    return true;
                });
                if(!complete||rejected)return {};
            }
            files_.swap(staged);built_=true;retry_=now+std::chrono::seconds(10);
            const auto it=files_.find(id);return it==files_.end()?std::string{}:it->second;
        }catch(...){return {};}
    }
};
}
