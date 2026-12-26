#pragma once
#include "loadout_projection.hpp"
namespace oxrmp::held {
inline Catalog& catalog() {static Catalog c;return c;}
// One owned third-person model per peer, outside Level.Objects/ALife/inventory.
// Swaps release the old model first; missing files/bones hide the item, never the player.
class Visual {
    std::uint64_t current_=0; IRenderVisual* model_=nullptr; Fmatrix world_{}; Asset asset_;
    bool visible_=false,stock_reload_=false; u16 right_=u16(-1),support_=u16(-1);
    std::chrono::steady_clock::time_point retry_{};
    u64 authored_=0; bool saved_mask_=false,applied_=false,known_=false;std::uint8_t mask_=0;
    bool bind_anchors(IKinematics* skeleton) {
        right_=support_=u16(-1);
        if(!skeleton)return false;
        const auto& names=catalog().anchors;const auto ref=support_anchor(asset_.one_hand,stock_reload_);
        if(names[0].empty()||names[ref].empty())return false;
        const auto right=skeleton->LL_BoneID(names[0].c_str()),support=skeleton->LL_BoneID(names[ref].c_str());
        if(right>=skeleton->LL_BoneCount()||support>=skeleton->LL_BoneCount()||right==support)return false;
        right_=right;support_=support;return true;
    }
    void release() {
        if(model_ && saved_mask_) if(auto* bones=model_->dcast_PKinematics()) {bones->LL_SetBonesVisible(authored_);bones->CalculateBones_Invalidate();}
        saved_mask_=applied_=false;
        visible_=false; if(model_ && GEnv.Render) GEnv.Render->model_Delete(model_);
        model_=nullptr;asset_=Asset{};right_=support_=u16(-1);
    }
public:
    Visual()=default; Visual(const Visual&)=delete; Visual& operator=(const Visual&)=delete;
    ~Visual() { release(); }
    unsigned select(std::uint64_t id,IKinematics* skeleton,bool known,std::uint8_t mask,std::uint64_t expected_model=0,bool stock_reload=false) {
        const auto now=std::chrono::steady_clock::now();
        stock_reload_=stock_reload;
        if(id!=current_) {release();current_=id;retry_={};}
        if(model_&&expected_model&&model_id(asset_.mesh)!=expected_model){release();retry_=now+std::chrono::seconds(2);return 0;}
        if(model_){
            // Actual reload can change the support bone without replacing
            // this same item/model. Also reborrow the current body's rig.
            if(!bind_anchors(skeleton)){visible_=false;return 0;}
            if(!applied_||known!=known_||mask!=mask_) if(auto* bones=model_->dcast_PKinematics()){
                loadout::project_addons(*bones,asset_.addon_status,known,mask);known_=known;mask_=mask;applied_=true;
            }
            return asset_.slot;
        }
        if(!id || !skeleton || now<retry_)return 0;
        retry_=now+std::chrono::seconds(2);
        if(!resolve(catalog(),id,asset_,[](const std::string& mesh){
            string_path filename; const auto path=mesh+".ogf"; return static_cast<bool>(FS.exist(filename,"$game_meshes$",path.c_str()));
        })) return 0;
        if(expected_model&&model_id(asset_.mesh)!=expected_model)return 0;
        if(!bind_anchors(skeleton))return 0;
        model_=GEnv.Render->model_Create(asset_.mesh.c_str());
        if(model_){
            if(auto* bones=model_->dcast_PKinematics()) if(bones->LL_BoneCount()<=64){
                authored_=bones->LL_GetBonesVisible(); saved_mask_=true;
                loadout::project_addons(*bones,asset_.addon_status,known,mask);
                known_=known;mask_=mask;applied_=true;
            }
            return asset_.slot;
        }
        return 0;
    }
    void position(IKinematics* skeleton,const Fmatrix& body) {
        visible_=false;
        // Never keep previous local bone indices across a same-model
        // reload/rig change or attach to a missing replacement anchor.
        if(!model_||!bind_anchors(skeleton))return;
        visible_=attach_frame(body,skeleton->LL_GetTransform(right_),skeleton->LL_GetTransform(support_),asset_.offset,world_);
        if(visible_) if(auto* bones=model_->dcast_PKinematics()) bones->CalculateBones();
    }
    void hide() {release();current_=0;retry_={};stock_reload_=false;}
    void submit(u32 context,IRenderable* root) {
        if(visible_ && model_) GEnv.Render->add_Visual(context,root,model_,world_);
    }
};
}
