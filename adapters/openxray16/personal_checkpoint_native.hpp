#pragma once
#include "oxrmp/personal_profile_store.hpp"
#include <filesystem>
#include <optional>
namespace oxrmp::personal_checkpoint_native {
// Native owner-thread hooks. A provider returning blocked must prevent new
// shared checkpoint admission; a local stock save may still finish normally.
// This object never receives a packet or executes a guest action.
enum class CaptureState {unused,blocked,captured};
struct Capture{CaptureState state{CaptureState::unused};Profile profile{};personal::Guid campaign{};std::vector<personal::CheckpointMember> members{};};
using CaptureHook=Capture(*)();using FinishHook=void(*)(bool);
class Gate final{
    CaptureHook capture_{};FinishHook finish_{};
    std::optional<Capture> current_;
    bool attempted_=false,sealed_=false;
public:
    Gate()=default;Gate(const Gate&)=delete;Gate& operator=(const Gate&)=delete;
    bool install(CaptureHook capture,FinishHook finish){
        if(capture_||!capture||!finish||current_)return false;
        capture_=capture;finish_=finish;return true;
    }
    void begin(bool force_block=false)noexcept{
        // A prior stock save attempt may have exited early; do not carry its
        // write-fence receipt into a different host save.
        finish(false);
        if(force_block){current_=Capture{CaptureState::blocked,{},{},{}};attempted_=sealed_=false;return;}
        if(!capture_)return;
        try{current_=capture_();}
        catch(...){current_=Capture{CaptureState::blocked,{},{},{}};}
        attempted_=sealed_=false;
    }
    bool seal(const std::filesystem::path& root,const Profile& profile,personal::Guid campaign,
              personal::CheckpointKey key,bool exact_native_witness)noexcept{
        if(!capture_&&!current_)return true; // legacy/solo path untouched
        if(!current_||attempted_)return false;
        attempted_=true;
        if(current_->state==CaptureState::unused){sealed_=true;return true;}
        if(current_->state!=CaptureState::captured||!exact_native_witness||current_->members.empty()||current_->members.size()>7||
           current_->campaign!=campaign||current_->profile.game!=profile.game||current_->profile.protocol!=profile.protocol||
           current_->profile.adapter!=profile.adapter||current_->profile.manifest!=profile.manifest)return false;
        try{
            const personal::Store store(root);
            const auto result=store.seal_checkpoint(profile,campaign,key,current_->members);
            return sealed_=result.status==personal::Status::created||result.status==personal::Status::restored;
        }catch(...){return false;}
    }
    // A separate closed-group recovery may only run when the existing live
    // capture provider contributed nothing, never in place of its state.
    bool unused_for_closed_group()const noexcept{
        return !attempted_&&!sealed_&&((!capture_&&!current_)||(current_&&current_->state==CaptureState::unused));
    }
    bool unused_sealed()const noexcept{return current_&&attempted_&&sealed_&&current_->state==CaptureState::unused;}
    void finish(bool package_published)noexcept{
        if(!current_)return;
        const bool ok=package_published&&sealed_;
        current_.reset();attempted_=sealed_=false;
        try{if(finish_)finish_(ok);}catch(...){}
    }
};
inline Gate& gate(){static Gate g;return g;}
inline bool install(CaptureHook capture,FinishHook finish){return gate().install(capture,finish);}
inline void begin(bool force_block=false)noexcept{gate().begin(force_block);}
inline bool seal(const std::filesystem::path& root,const Profile& p,personal::Guid c,personal::CheckpointKey k,bool witness)noexcept{return gate().seal(root,p,c,k,witness);}
inline bool unused_for_closed_group()noexcept{return gate().unused_for_closed_group();}
inline bool unused_sealed()noexcept{return gate().unused_sealed();}
inline void finish(bool published)noexcept{gate().finish(published);}
}
