#pragma once
#include "loadout_projection.hpp"
namespace oxrmp::held {
inline Catalog& catalog() {static Catalog c;return c;}
// One owned third-person model per peer, outside Level.Objects/ALife/inventory.
// Swaps release the old model first; missing files/bones hide the item, never the player.
class Visual {
    std::uint64_t current_=0; IRenderVisual* model_=nullptr; Fmatrix world_{}; Asset asset_;
    bool visible_=false; u16 right_=u16(-1),support_=u16(-1);
    std::chrono::steady_clock::time_point retry_{};
    u64 authored_=0; bool saved_mask_=false,applied_=false,known_=false;std::uint8_t mask_=0;
    void release() {
        if(model_ && saved_mask_) if(auto* bones=model_->dcast_PKinematics()) {bones->LL_SetBonesVisible(authored_);bones->CalculateBones_Invalidate();}
        saved_mask_=applied_=false;
        visible_=false; if(model_ && GEnv.Render) GEnv.Render->model_Delete(model_);
        model_=nullptr;asset_=Asset{};right_=support_=u16(-1);
    }
public:
    Visual()=default; Visual(const Visual&)=delete; Visual& operator=(const Visual&)=delete;
    ~Visual() { release(); }
    unsigned select(std::uint64_t id,IKinematics* skeleton,bool known,std::uint8_t mask,std::uint64_t expected_model=0) {
        const auto now=std::chrono::steady_clock::now();
        if(id!=current_) {release();current_=id;retry_={};}
        if(model_&&expected_model&&model_id(asset_.mesh)!=expected_model){release();retry_=now+std::chrono::seconds(2);return 0;}
        if(model_){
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
        const auto& names=catalog().anchors; const auto ref=asset_.one_hand?2u:1u;
        if(names[0].empty() || names[ref].empty()) return 0;
        right_=skeleton->LL_BoneID(names[0].c_str()); support_=skeleton->LL_BoneID(names[ref].c_str());
        if(right_>=skeleton->LL_BoneCount() || support_>=skeleton->LL_BoneCount() || right_==support_) return 0;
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
        visible_=false; if(!model_||!skeleton||right_>=skeleton->LL_BoneCount()||support_>=skeleton->LL_BoneCount()) return;
        visible_=attach_frame(body,skeleton->LL_GetTransform(right_),skeleton->LL_GetTransform(support_),asset_.offset,world_);
        if(visible_) if(auto* bones=model_->dcast_PKinematics()) bones->CalculateBones();
    }
    void hide() {release();current_=0;retry_={};}
    void submit(u32 context,IRenderable* root) {
        if(visible_ && model_) GEnv.Render->add_Visual(context,root,model_,world_);
    }
};
}
