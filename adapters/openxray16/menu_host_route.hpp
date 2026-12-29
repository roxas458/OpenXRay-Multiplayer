#pragma once
#include "native_arrival_writer.hpp"
#include "menu_host_loaded_group.hpp"
#include "remote_live_group_save.hpp"
#include "dropin_local_package.hpp"
#include "pending_inventory_startup.hpp"
#include "managed_rejoin_timing.hpp"
#include <thread>
#include <memory>

namespace oxrmp::menu_host_route {
inline bool no_private_members(const std::filesystem::path& transfer)noexcept{
    try{
        namespace fs=std::filesystem;
        if(!dropin_local::seeded(transfer)||!dropin_local::io::private_dir(transfer.parent_path()))return false;
        std::error_code ec;const auto state=fs::symlink_status(transfer.parent_path()/"oxrmp-personal-v1",ec);
        // A retained archive can only have been created for an actual
        // enrolled group. An absent personal root in such a campaign is
        // lost data, not proof this is a never-enrolled host.
        return state.type()==fs::file_type::not_found&&(!ec||ec==std::errc::no_such_file_or_directory)&&
            remote_common_archive::missing_leaf(transfer.parent_path()/"common-save-receipts-v1");
    }catch(...){return false;}
}
// No peer body exists in this path. A dormant group may be carried only
// after exact local immutable capture and whole-member verification. Retain the single verified native
// arrival image by value across actual stock source scene teardown. A newer
// destination writer, not the old saved bytes, will establish publication.
class Run final {
    enum class Phase{sealed,departing,read,loaded,writer,entered,failed};
    Phase phase_=Phase::sealed;
    native_arrival_writer::Proof proof_;
    std::filesystem::path stock_,transfer_;
    const std::thread::id thread_=std::this_thread::get_id();
    std::uint64_t started_{};
    std::optional<pending_inventory::LoadedCheckpoint> loaded_;
    std::optional<save_world_witness::Scope> owner_;
    std::string writer_;
    std::unique_ptr<menu_host_loaded_group::Travel> group_;
    std::unique_ptr<remote_live_group_save::Travel> remote_;
    bool owner()const noexcept{return thread_==std::this_thread::get_id();}
    bool fail()noexcept{phase_=Phase::failed;return false;}
    personal::CheckpointKey key()const noexcept{return {proof_.scope.level,proof_.image->receipt,proof_.image->bytes.size()};}
    bool group_reader_current(pending_inventory::ReaderWorld actual)const noexcept{
        if(group_)return pending_inventory::follows_group_departure(group_->source_reader().reader,actual);
        if(remote_){
            const auto& source=remote_->source().world;
            return pending_inventory::follows_group_departure({source.scene_birth,source.stock_load},actual);
        }
        // Never-enrolled host: there is no prior saved party reader. The
        // exact arrival pin, bytes, world, actor and graph/node still apply.
        return true;
    }
    bool same_loaded(const pending_inventory::LoadedCheckpoint& f)const noexcept{
        return f.world==proof_.scope.world&&f.campaign==proof_.campaign&&f.actor==proof_.scope.actor&&
            resident_inventory::same_checkpoint(f.key,key())&&f.reader.scene&&f.reader.load&&group_reader_current(f.reader);
    }
    bool current(const save_world_witness::Scope& live,const pending_inventory::LoadedCheckpoint& f,
                 const std::filesystem::path& transfer)const noexcept{
        return owner()&&loaded_&&same_loaded(f)&&f.reader==loaded_->reader&&live.valid()&&live.members.size()==1&&
            live.world==proof_.scope.world&&live.level==proof_.scope.level&&live.actor==proof_.scope.actor&&
            live.epoch!=proof_.source_scope.epoch&&transfer==transfer_&&group_current();
    }
    bool group_current()const noexcept{return group_?group_->current(transfer_,key()):(remote_?remote_->current(transfer_,key()):no_private_members(transfer_));}
    bool image_disk()const{
        const auto file=stock_/(proof_.slot+".scop");
        return dropin_local::io::separate(transfer_,stock_)&&dropin_local::detail::single_cache_file(file)&&
            dropin_local::io::equal_bytes(file,proof_.image->bytes);
    }
    bool disk()const{return image_disk()&&group_current();}
    Run(native_arrival_writer::Proof proof,std::filesystem::path stock,std::filesystem::path transfer,std::uint64_t now,
        std::unique_ptr<menu_host_loaded_group::Travel> group,std::unique_ptr<remote_live_group_save::Travel> remote)
        :proof_(std::move(proof)),stock_(std::move(stock)),transfer_(std::move(transfer)),started_(now),group_(std::move(group)),remote_(std::move(remote)){}
public:
    Run(Run&&)=default;Run(const Run&)=delete;
    static std::optional<Run> seal(const native_arrival_writer::Proof& proof,const std::filesystem::path& stock,
        const std::filesystem::path& transfer,std::uint64_t now,std::unique_ptr<menu_host_loaded_group::Travel> group={},std::unique_ptr<remote_live_group_save::Travel> remote={},
        std::optional<remote_live_group_save::Images> detached={})noexcept{
        try{
            const auto& a=proof.source_scope;const auto& b=proof.scope;
            if(!now||!a.valid()||!b.valid()||a.members.size()!=1||b.members.size()!=1||a.actor!=0||b.actor!=0||
               !(a.world==b.world)||a.epoch!=b.epoch||a.level==b.level||proof.campaign==personal::Guid{}||
               !proof.nonce||!proof.transaction||!proof.changer||!(proof.source_generation&1u)||!native_arrival_writer::valid(proof.target)||!proof.image||
               !checkpoint_size::valid_image(proof.image->bytes.size())||!proof.image->receipt||!proof.world||!(proof.world->party==b)||
               !proof.world->object_digest||!proof.world->journal.digest||!proof.world->journal.bytes||
               proof.slot!="oxrmp_tr_"+std::to_string(proof.nonce)+"_"+std::to_string(proof.transaction)+"_1"||
               !checkpoint_file::valid_slot(proof.slot)||!dropin_local::seeded(transfer)||dropin_local::marker(transfer)!=proof.campaign)return {};
            if((group&&remote)||bool(remote)!=bool(detached))return {};
            Run out(proof,stock,transfer,now,std::move(group),std::move(remote));
            if(!out.image_disk())return {};
            if(out.group_&&!out.group_->seal_arrival(proof,transfer))return {};
            if(out.remote_&&!out.remote_->seal_arrival(proof,transfer,*detached))return {};
            return out.disk()?std::optional<Run>(std::move(out)):std::nullopt;
        }catch(...){return {};}
    }
    const std::string& slot()const noexcept{return proof_.slot;}
    bool expired(std::uint64_t now)const noexcept{return !owner()||now<started_||now-started_>=managed_rejoin_timing::native_load_ms+managed_rejoin_timing::host_export_ms;}
    bool departed()noexcept{if(!owner())return false;if(phase_!=Phase::sealed)return fail();phase_=Phase::departing;return true;}
    party_disk::Pinned pin(const char* slot,std::uint64_t now)noexcept{
        try{if(!owner())return {};if(expired(now)||phase_!=Phase::departing||!slot||proof_.slot!=slot||!disk()){fail();return {};}
            return proof_.image;
        }catch(...){fail();return {};}
    }
    bool input(const char* slot,const void* bytes,std::size_t n,std::uint64_t now)noexcept{
        if(!owner())return false;
        if(expired(now)||phase_!=Phase::departing||!slot||proof_.slot!=slot||!bytes||n!=proof_.image->bytes.size()||
           std::memcmp(bytes,proof_.image->bytes.data(),n)||!group_current())return fail();
        phase_=Phase::read;return true;
    }
    bool consumed()const noexcept{return owner()&&phase_==Phase::read;}
    bool loaded(const pending_inventory::LoadedCheckpoint& f,std::uint32_t graph,std::uint32_t node,std::uint64_t now)noexcept{
        if(!owner())return false;
        if(expired(now)||phase_!=Phase::read||!same_loaded(f)||graph!=proof_.target.graph||node!=proof_.target.node||!group_current())return fail();
        // Forward only the original unspent first trial (if one exists)
        // through this actual completed verified arrival. Ordinary restored
        // groups do not create a receipt. A failed departure never moves it.
        if(remote_&&!remote_->loaded_first(transfer_,f))return fail();
        if(group_&&!remote_live_group_save::Capture::carry_dormant_arrival_first(*group_,f))return fail();
        loaded_=f;phase_=Phase::loaded;return true;
    }
    bool waiting()const noexcept{return owner()&&phase_==Phase::loaded;}
    std::optional<std::string> prepare(const save_world_witness::Scope& live,const pending_inventory::LoadedCheckpoint& f,
            const std::filesystem::path& transfer,std::uint32_t generation,std::uint64_t now)noexcept{
        try{
            if(!owner())return {};
            if(expired(now)||phase_!=Phase::loaded||!generation||!current(live,f,transfer)){fail();return {};}
            writer_="oxrmp_cp_154_"+std::to_string(proof_.nonce)+"_"+std::to_string(proof_.transaction)+"_"+std::to_string(generation);
            if(!checkpoint_file::valid_slot(writer_)){fail();return {};}
            owner_=live;phase_=Phase::writer;return writer_;
        }catch(...){fail();return {};}
    }
    bool enter(const char* slot,const save_world_witness::Scope& live,const pending_inventory::LoadedCheckpoint& f,
            const std::filesystem::path& transfer,std::uint64_t now)noexcept{
        if(!owner())return false;
        if(expired(now)||phase_!=Phase::writer||!slot||writer_!=slot||!owner_||!(live==*owner_)||!current(live,f,transfer))return fail();
        phase_=Phase::entered;return true;
    }
    bool entered()const noexcept{return owner()&&phase_==Phase::entered;}
};
}
