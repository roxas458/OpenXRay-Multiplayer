#pragma once
#include "oxrmp/observer_control.hpp"
#include <memory>
#include <string>
#include <vector>

namespace oxrmp::observer_control {
struct Presentation {Lease lease;companion_input::BodyPose pose;bool moving{};Direction direction=Direction::forward;};
// Render-only slots keyed by the exact weak native body+offer identity, not a
// stock ID. Old frames cannot resurrect a revoked model or create duplicates.
template<class Mesh>class DisplayBook final{
    struct Slot{std::optional<Lease> lease;std::string model;std::unique_ptr<Mesh> mesh;};
    std::array<Slot,bootstrap::max_guests> slots_{};
    static bool valid(const Presentation& row){
        return row.lease.alive()&&companion_input::valid(row.pose)&&row.direction<=Direction::right;
    }
public:
    void clear(){for(auto& r:slots_)r={};}
    // Supplemental exact presentation only, no allocation or body authority.
    template<class Visitor>void visit_live(Visitor&& visit){
        for(auto& slot:slots_)if(slot.lease){
            if(!slot.lease->alive()){slot={};continue;}
            if(slot.mesh)visit(*slot.mesh,*slot.lease,slot.model);
        }
    }
    template<class Factory,class Place>std::size_t sync(const std::vector<Presentation>& rows,const std::string& model,Factory create,Place place){
        if(model.empty()||rows.size()>slots_.size()){clear();return 0;}
        for(auto& slot:slots_)if(slot.lease){
            bool keep=false;for(const auto& row:rows)if(valid(row)&&slot.model==model&&slot.lease->same_lifetime(row.lease))keep=true;
            if(!keep)slot={};
        }
        std::size_t count=0;
        for(std::size_t i=0;i<rows.size();++i){
            const auto& row=rows[i];if(!valid(row))continue;
            bool duplicate=false;for(std::size_t j=0;j<i;++j)if(rows[j].lease.same_lifetime(row.lease))duplicate=true;
            if(duplicate)continue;
            Slot* selected=nullptr,*empty=nullptr;
            for(auto& slot:slots_){
                if(!slot.lease&&!empty)empty=&slot;
                if(slot.lease&&slot.lease->same_lifetime(row.lease)){selected=&slot;break;}
            }
            if(!selected&&empty){selected=empty;selected->lease=row.lease;selected->model=model;selected->mesh=create(model);}
            if(selected&&selected->mesh){
                if(place(*selected->mesh,row))++count;else selected->mesh.reset();
            }
        }
        return count;
    }
};
}
