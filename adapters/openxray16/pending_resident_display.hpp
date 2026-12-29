#pragma once
#include "oxrmp/observer_control.hpp"
#include "managed_avatar.hpp"
#include "oxrmp/party_gadget.hpp"
#include <memory>
#include <chrono>
#include <string>
#include <vector>

namespace oxrmp::observer_control {
struct Presentation {
    Lease lease;companion_input::BodyPose pose;bool moving{};Direction direction=Direction::forward;
    std::optional<managed_avatar::Frame> actual{};lifetime::Mark role{};
    bool frame_local{};party_gadget::Mount detector{};std::string nickname; // authenticated native host display only
};
inline bool valid_presentation(const Presentation& row){
    if(!row.lease.alive()||!companion_input::valid(row.pose)||row.direction>Direction::right||
       (row.actual&&(!row.role.alive()||!managed_avatar::valid(*row.actual,row.pose)))||!party_gadget::detector(row.detector))return false;
    if(!row.frame_local)return !row.detector.present()&&row.nickname.empty();
    return row.actual&&row.role.alive()&&row.pose.health&&(!row.detector.present()||!row.actual->held);
}
// Render-only slots keyed by the exact weak native body+offer identity, not a
// stock ID. Old frames cannot resurrect a revoked model or create duplicates.
template<class Mesh>class DisplayBook final{
    using Clock=std::chrono::steady_clock;
    struct Slot{std::optional<Lease> lease;std::string model;std::unique_ptr<Mesh> mesh;std::optional<lifetime::Mark> role{};Clock::time_point retry_at{};};
    std::array<Slot,bootstrap::max_guests> slots_{};
    static bool valid(const Presentation& row){return valid_presentation(row);}
    static const std::string& model_for(const Presentation& row,const std::string& fallback){return row.actual?row.actual->model:fallback;}
public:
    void clear(){for(auto& r:slots_)r={};}
    // Supplemental exact presentation only, no allocation or body authority.
    template<class Visitor>void visit_live(Visitor&& visit){
        for(auto& slot:slots_)if(slot.lease){
            if(!slot.lease->alive()||(slot.role&&!slot.role->alive())){slot={};continue;}
            if(slot.mesh)visit(*slot.mesh,*slot.lease,slot.model);
        }
    }
    template<class Factory,class Place>std::size_t sync(const std::vector<Presentation>& rows,const std::string& model,Factory create,Place place,Clock::time_point now=Clock::now()){
        if(rows.size()>slots_.size()){clear();return 0;}
        for(auto& slot:slots_)if(slot.lease){
            bool keep=false;for(const auto& row:rows)if(valid(row)&&slot.model==model_for(row,model)&&slot.lease->same_lifetime(row.lease))keep=true;
            if(!keep)slot={};
        }
        std::size_t count=0;
        for(std::size_t i=0;i<rows.size();++i){
            const auto& row=rows[i];const auto& chosen=model_for(row,model);if(!valid(row)||chosen.empty())continue;
            bool duplicate=false;for(std::size_t j=0;j<i;++j)if(rows[j].lease.same_lifetime(row.lease))duplicate=true;
            if(duplicate)continue;
            Slot* selected=nullptr,*empty=nullptr;
            for(auto& slot:slots_){
                if(!slot.lease&&!empty)empty=&slot;
                if(slot.lease&&slot.lease->same_lifetime(row.lease)){selected=&slot;break;}
            }
            if(!selected&&empty){selected=empty;selected->lease=row.lease;selected->model=chosen;}
            if(!selected)continue;
            // Never construct a fallback or different role under the same
            // exact displayed native lease. A local missing model, however,
            // is not a permanent revocation of the live exact role.
            if(selected->role&&(!row.actual||!selected->role->same(row.role))){selected->mesh.reset();continue;}
            if(row.actual&&!selected->role)selected->role=row.role; // even a failed first allocation is exact-native only
            if(!selected->mesh&&now>=selected->retry_at){
                selected->retry_at=now+std::chrono::seconds(2);selected->mesh=create(chosen);
            }
            if(selected->mesh){
                if(place(*selected->mesh,row)){if(row.actual)selected->role=row.role;++count;}
                else{selected->mesh.reset();selected->retry_at=now+std::chrono::seconds(2);}
            }
        }
        return count;
    }
};
}
