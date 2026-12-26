#pragma once
#include "loadout_projection.hpp"
#include "oxrmp/visual_overlay.hpp"
#include "native_mount_pose.hpp"
namespace oxrmp::held {
inline Catalog& catalog() {static Catalog c;return c;}
// One owned third-person model per peer, outside Level.Objects/ALife/inventory.
// Swaps release the old model first; missing files/bones hide the item, never the player.
class Visual {
    std::uint64_t current_=0; IRenderVisual* model_=nullptr; Fmatrix world_{}; Asset asset_;
    bool visible_=false,stock_reload_=false; u16 right_=u16(-1),support_=u16(-1);
    std::chrono::steady_clock::time_point retry_{};
    u64 authored_=0; bool saved_mask_=false,applied_=false,known_=false;std::uint8_t mask_=0;
    // This existing held mesh remembers that the same actual gear already
    // had a verified native mount. An omitted/expired observation must not
    // turn a previously observed back-mounted rifle into a fake hand item.
    bool mount_seen_=false;std::uint64_t mount_item_{},mount_model_{};
    std::optional<visual_overlay::WeaponMount> mount_;
    const IKinematics* mount_rig_{};std::uint64_t mount_rig_hash_{};
    unsigned animation_slot()const noexcept{return mount_&&mount_->strapped?0:asset_.slot;}
    void observe_mount(std::uint64_t item,std::uint64_t model,const visual_overlay::WeaponMount* actual){
        if(item&&(mount_item_!=item||(model&&mount_model_!=model))){
            mount_seen_=false;mount_item_=item;mount_model_=model;
        }
        mount_.reset();
        if(item&&model&&actual){mount_seen_=true;if(visual_overlay::valid(*actual))mount_=*actual;}
    }

    bool bind_anchors(IKinematics* skeleton) {
        right_=support_=u16(-1);
        if(!skeleton)return false;
        if(mount_seen_&&!mount_)return false; // no stale exact-to-legacy hand fallback
        if(mount_){
            if(mount_rig_!=skeleton){
                mount_rig_=skeleton;mount_rig_hash_=corpse_pose::native_rig::signature(*skeleton);
            }
            const auto& m=*mount_;
            if(!mount_rig_hash_||mount_rig_hash_!=m.rig||m.right>=skeleton->LL_BoneCount()||m.support>=skeleton->LL_BoneCount()||
               m.right==skeleton->LL_GetBoneRoot()||m.support==skeleton->LL_GetBoneRoot()||
               !skeleton->LL_GetBoneVisible(m.right)||!skeleton->LL_GetBoneVisible(m.support)||
               (m.strapped&&!asset_.strap_offset))return false;
            const auto& offset=m.strapped?*asset_.strap_offset:asset_.offset;
            if(native_mount_offset_id(offset)!=m.offset)return false;
            right_=m.right;support_=m.support;return true;
        }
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
        model_=nullptr;asset_=Asset{};right_=support_=u16(-1);mount_rig_=nullptr;mount_rig_hash_=0;
    }
public:
    Visual()=default; Visual(const Visual&)=delete; Visual& operator=(const Visual&)=delete;
    ~Visual() { release(); }
    unsigned select(std::uint64_t id,IKinematics* skeleton,bool known,std::uint8_t mask,std::uint64_t expected_model=0,bool stock_reload=false,const visual_overlay::WeaponMount* actual_mount=nullptr) {
        const auto now=std::chrono::steady_clock::now();
        stock_reload_=stock_reload;
        observe_mount(id,expected_model,actual_mount);
        if(id!=current_) {release();current_=id;retry_={};}
        if(model_&&expected_model&&model_id(asset_.mesh)!=expected_model){release();retry_=now+std::chrono::seconds(2);return 0;}
        if(model_){
            // Actual reload can change the support bone without replacing
            // this same item/model. Also reborrow the current body's rig.
            if(!bind_anchors(skeleton)){visible_=false;return 0;}
            if(!applied_||known!=known_||mask!=mask_) if(auto* bones=model_->dcast_PKinematics()){
                loadout::project_addons(*bones,asset_.addon_status,known,mask);known_=known;mask_=mask;applied_=true;
            }
            return animation_slot();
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
            return animation_slot();
        }
        return 0;
    }
    void position(IKinematics* skeleton,const Fmatrix& body) {
        visible_=false;
        // Never keep previous local bone indices across a same-model
        // reload/rig change or attach to a missing replacement anchor.
        if(!model_||!bind_anchors(skeleton))return;
        if(mount_){
            const auto& offset=mount_->strapped?*asset_.strap_offset:asset_.offset;
            visible_=attach_stock_frame(body,skeleton->LL_GetTransform(right_),skeleton->LL_GetTransform(support_),offset,world_);
        }else visible_=attach_frame(body,skeleton->LL_GetTransform(right_),skeleton->LL_GetTransform(support_),asset_.offset,world_);
        if(visible_) if(auto* bones=model_->dcast_PKinematics()) bones->CalculateBones();
    }
    void hide() {release();current_=0;retry_={};stock_reload_=false;mount_.reset();}
    void submit(u32 context,IRenderable* root) {
        if(visible_ && model_) GEnv.Render->add_Visual(context,root,model_,world_);
    }
};
}
