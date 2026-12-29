#include "dropin_local_package.hpp"
#include "remote_common_archive.hpp"
#include "host_epoch_owner.hpp"
#include "menu_host_route.hpp"
#include "remote_manual_load.hpp"
#include <chrono>
#include <iostream>
using namespace oxrmp;
using namespace dropin_local;
namespace fs=std::filesystem;
#define CHECK(v) do {if(!(v)){std::cerr<<"local package failed "<<__LINE__<<": " #v "\n";return 1;}}while(false)
int main(){
    const auto temp=fs::temp_directory_path()/("oxrmp-local-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directory(temp);
    struct Cleanup{fs::path d;~Cleanup(){std::error_code e;fs::remove_all(d,e);}} cleanup{temp};
    const auto trusted=temp/"campaign", saves=temp/"guest", bad=temp/"not-empty";fs::create_directory(saves);
    fs::create_directory(bad);{std::ofstream f(bad/"unrelated");f<<"stock";}
    CHECK(!initialize(bad));CHECK(!initialize("relative"));CHECK(!discover(trusted));
    const auto id=initialize(trusted);CHECK(id&&initialize(trusted)==id&&marker(trusted)==id);
    const auto other=initialize(temp/"other");CHECK(other&&other!=id);
    CHECK(!seeded(trusted)&&!seeded_exact(trusted,*id));CHECK(claim(trusted,*id));CHECK(!claim(trusted,*id)&&seeded(trusted));
    CHECK(seeded_exact(trusted,*id)&&!seeded_exact(trusted,*other)&&!seeded_exact(trusted,Guid{}));
    auto world=party_profile::World{{1,2},{3,4}};
    Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"t"),wire_version};
    const checkpoint_file::Header h{UINT32_MAX,7,128};std::string bytes="actual-local-compressed-fixture";
    const auto image=party_disk::capture(h.data(),bytes.data(),bytes.size());CHECK(image);
    const bootstrap::BaselineId base{11,campaign_level_id(profile.adapter),image->receipt,image->bytes.size(),1};
    auto m=describe(profile,world,*id,base);CHECK(m);
    auto wrong=*m;wrong.world.spawn[0]++;CHECK(!publish(trusted,wrong,image));
    wrong=*m;wrong.slot="../manual";CHECK(!publish(trusted,wrong,image));
    wrong=*m;wrong.campaign=*other;CHECK(!publish(trusted,wrong,image));
    {io::PublishLock held(trusted);CHECK(held);ExportError why{};CHECK(!publish(trusted,*m,image,&why)&&why==ExportError::busy);}
    const auto full=temp/"full";auto id2=initialize(full);CHECK(id2&&claim(full,*id2));
    auto full_m=*m;full_m.campaign=*id2;
    for(std::size_t i=0;i<max_exports;++i){std::ofstream f(full/("oxrmp_cp_150_1_1_"+std::to_string(i+1)+".scop"));f<<"x";}
    ExportError why{};CHECK(!publish(full,full_m,image,&why)&&why==ExportError::quota);CHECK(!discover(full));
    CHECK(!fits(export_capacity,1,1,false,false,1024,free_reserve+8192));
    CHECK(!fits(UINT64_MAX,0,0,false,false,1024,UINT64_MAX));
    CHECK(!fits(0,0,0,false,false,1024,free_reserve));
    CHECK(fits(0,0,0,false,false,1024,free_reserve+8192));
    // Process interrupted while staging the single mutable candidate pointer.
    // The verified stock pair and independently verified next checkpoint can
    // still publish, while no earlier staged bytes are consumed or erased.
    const auto restart_dir=temp/"candidate-restart";
    const auto restart_id=initialize(restart_dir);CHECK(restart_id&&claim(restart_dir,*restart_id));
    auto restart_manifest=describe(profile,world,*restart_id,base);CHECK(restart_manifest);
    const auto old_stage=restart_dir/"candidate.bin.writing";
    CHECK(io::make_private_leaf(old_stage));
    const Bytes partial_pointer{1,2,3};{std::ofstream f(old_stage/"payload",std::ios::binary);
        f.write(reinterpret_cast<const char*>(partial_pointer.data()),partial_pointer.size());}
    CHECK(!discover(restart_dir)&&publish(restart_dir,*restart_manifest,image));
    CHECK(io::equal_bytes(old_stage/"payload",partial_pointer));
    const auto second_stage=restart_dir/"candidate.bin.writing.1";
    CHECK(io::make_private_leaf(second_stage)); // crash before even opening payload
    auto next_base=base;++next_base.epoch;
    const auto next_restart=describe(profile,world,*restart_id,next_base);CHECK(next_restart);
    CHECK(publish(restart_dir,*next_restart,image));
    const auto current_restart=discover(restart_dir);CHECK(current_restart&&same(*current_restart,*next_restart));
    CHECK(io::equal_bytes(old_stage/"payload",partial_pointer)&&fs::is_empty(second_stage));
    CHECK(!fs::exists(restart_dir/"candidate.bin.writing.2")); // only our own new stage was cleaned
    const auto invalid_stage=restart_dir/"candidate.bin.writing.2";
    CHECK(io::make_private_leaf(invalid_stage));
    {std::ofstream f(invalid_stage/"payload",std::ios::binary);f.seekp(format::max_bytes);f.put('x');}
    ++next_base.epoch;
    const auto blocked_restart=describe(profile,world,*restart_id,next_base);CHECK(blocked_restart);
    CHECK(!publish(restart_dir,*blocked_restart,image));
    const auto still_current=discover(restart_dir);CHECK(still_current&&same(*still_current,*next_restart));
    CHECK(fs::file_size(invalid_stage/"payload")==format::max_bytes+1);
    // Model a corrupt committed pointer separately. An interrupted-stage
    // retry must not bypass the failed actual candidate validation.
    CHECK(fs::remove(invalid_stage/"payload")&&fs::remove(invalid_stage));
    {std::ofstream f(restart_dir/"candidate.bin",std::ios::binary|std::ios::trunc);
        f.write(reinterpret_cast<const char*>(partial_pointer.data()),partial_pointer.size());}
    CHECK(!publish(restart_dir,*blocked_restart,image)&&!discover(restart_dir));
    CHECK(io::equal_bytes(restart_dir/"candidate.bin",partial_pointer));
    // Crash during immutable image/metadata writes; the same proven
    // checkpoint retries using a fresh stage, never using old payloads.
    const auto immutable_dir=temp/"immutable-restart";
    const auto immutable_id=initialize(immutable_dir);CHECK(immutable_id&&claim(immutable_dir,*immutable_id));
    const auto immutable=describe(profile,world,*immutable_id,base);CHECK(immutable);
    const auto image_stage=immutable_dir/(immutable->slot+".scop.writing");
    const auto label_stage=immutable_dir/(immutable->slot+".baseline.writing");
    CHECK(io::make_private_leaf(image_stage)&&io::make_private_leaf(label_stage));
    const Bytes partial_image{6,7,8,9},partial_label{4,5};
    {std::ofstream f(image_stage/"payload",std::ios::binary);
        f.write(reinterpret_cast<const char*>(partial_image.data()),partial_image.size());}
    {std::ofstream f(label_stage/"payload",std::ios::binary);
        f.write(reinterpret_cast<const char*>(partial_label.data()),partial_label.size());}
    const auto prior_usage=cache_usage(immutable_dir,*immutable);
    CHECK(prior_usage&&prior_usage->bytes==partial_image.size()+partial_label.size()&&!prior_usage->images&&!prior_usage->labels);
    CHECK(!discover(immutable_dir)&&publish(immutable_dir,*immutable,image)&&verify_export(immutable_dir,*immutable));
    CHECK(io::equal_bytes(image_stage/"payload",partial_image)&&io::equal_bytes(label_stage/"payload",partial_label));
    CHECK(!fs::exists(immutable_dir/(immutable->slot+".scop.writing.1"))&&!fs::exists(immutable_dir/(immutable->slot+".baseline.writing.1")));
    // An interrupted retirement receipt cannot be interpreted as retired.
    // Once the next actual commit completes, seal under the publisher lock.
    const auto retire_stage=immutable_dir/(immutable->slot+".retired.writing");
    CHECK(io::make_private_leaf(retire_stage));
    {std::ofstream f(retire_stage/"payload",std::ios::binary);f.put('x');}
    auto next_immutable_base=base;++next_immutable_base.generation;
    const auto next_immutable=describe(profile,world,*immutable_id,next_immutable_base);CHECK(next_immutable);
    CHECK(publish(immutable_dir,*next_immutable,image));
    const auto retired_record=dropin_local::detail::retirement_marker(immutable_dir/(immutable->slot+".retired"));
    CHECK(retired_record&&same(*retired_record,*immutable)&&fs::file_size(retire_stage/"payload")==1);
    // Exact staged names with unknown children remain fenced.
    ++next_immutable_base.generation;
    const auto blocked_immutable=describe(profile,world,*immutable_id,next_immutable_base);CHECK(blocked_immutable);
    const auto bad_stage=immutable_dir/(blocked_immutable->slot+".scop.writing");
    CHECK(io::make_private_leaf(bad_stage));
    {std::ofstream f(bad_stage/"unknown");f.put('x');}
    CHECK(!publish(immutable_dir,*blocked_immutable,image)&&fs::exists(bad_stage/"unknown"));
    const auto unchanged_immutable=discover(immutable_dir);
    CHECK(unchanged_immutable&&same(*unchanged_immutable,*next_immutable));
    CHECK(!read(trusted,profile,base));CHECK(!discover(trusted));CHECK(publish(trusted,*m,image));CHECK(publish(trusted,*m,image));
    auto d=discover(trusted);CHECK(d&&same(*d,*m)&&verify_export(trusted,*d));auto r=read(trusted,profile,base);CHECK(r&&same(*r,*m));
    auto b2=base;++b2.generation;CHECK(!read(trusted,profile,b2));auto p2=profile;p2.adapter="openxray16:Jupiter";CHECK(!read(trusted,p2,base));
    CHECK(!stage(trusted,trusted,*r,77));CHECK(!stage(trusted,saves,*r,0));
    {std::ofstream f(saves/"quicksave.scop");f<<"leave me alone";}
    auto local=stage(trusted,saves,*r,77);CHECK(local&&matches(saves,*local));CHECK(local->image->bytes==image->bytes);CHECK(!fs::exists(saves/(local->slot+".scop")));
    CHECK(!stage(trusted,saves,*r,77));CHECK(stage(trusted,saves,*r,78)); // never overwrite
    {std::ifstream f(saves/"quicksave.scop");std::string a;std::getline(f,a);CHECK(a=="leave me alone");}
    {std::fstream f(trusted/(m->slot+".scop"),std::ios::in|std::ios::out|std::ios::binary);f.seekp(-1,std::ios::end);f.put('x');}
    CHECK(!verify_export(trusted,*m));CHECK(!stage(trusted,saves,*m,79));CHECK(!publish(trusted,*m,image));CHECK(matches(saves,*local));
    CHECK(!stage(trusted,temp,*m,97));
#ifndef _WIN32
    fs::create_directory_symlink(trusted,temp/"alias");CHECK(!discover(temp/"alias"));CHECK(!stage(temp/"alias",saves,*m,77));
#endif
    // Actual repeated publication cannot permanently exhaust our generated
    // transfer cache. Keep current/old in-use/unknown data, no stock or
    // personal files are a retention target.
    const auto endurance=temp/"endurance";
    const auto endurance_campaign=initialize(endurance);CHECK(endurance_campaign&&claim(endurance,*endurance_campaign));
    const auto save_name=[&](std::uint32_t gen,std::uint64_t epoch=91){
        auto b=base;b.epoch=epoch;b.generation=gen;
        return describe(profile,world,*endurance_campaign,b);
    };
    for(std::uint32_t gen=1;gen<=max_exports;++gen){const auto current=save_name(gen);CHECK(current&&publish(endurance,*current,image));}
    const auto first=save_name(1),previous=save_name(static_cast<std::uint32_t>(max_exports));
    CHECK(first&&previous&&discover(endurance)&&same(*discover(endurance),*previous));
    const auto pin=endurance/(first->slot+".scop"),pin_copy=temp/"pinned-export.scop";
    CHECK(fs::exists(pin));
    std::error_code pin_error;fs::create_hard_link(pin,pin_copy,pin_error);
    // Exact corrupt and unknown generated names must never be treated as
    // disposable, even though they count against the cache quota.
    const auto corrupt=save_name(2);CHECK(corrupt);
    {std::fstream f(endurance/(corrupt->slot+".scop"),std::ios::in|std::ios::out|std::ios::binary);f.seekp(-1,std::ios::end);f.put('X');}
    const auto unknown=endurance/"oxrmp_cp_150_999_1_999.scop";
    {std::ofstream f(unknown);f<<"unverified";}
    // A prior generated pair with an exact historical manifest, but no
    // explicit retirement receipt, may be recovered only within the SAME
    // epoch and strictly earlier generation.
    const auto legacy=save_name(3);CHECK(legacy&&fs::remove(endurance/(legacy->slot+".retired")));
    // Model an interrupted already-sealed retirement, image removed first.
    const auto interrupted=save_name(4);CHECK(interrupted&&fs::exists(endurance/(interrupted->slot+".retired")));
    CHECK(fs::remove(endurance/(interrupted->slot+".scop")));
    const auto next=save_name(25);CHECK(next);
    {
        io::CacheUseLock active_reader(endurance,false);CHECK(active_reader);
        ExportError held_error{};
        CHECK(!publish(endurance,*next,image,&held_error)&&held_error==ExportError::busy);
        CHECK(fs::exists(endurance/(previous->slot+".scop"))&&fs::exists(endurance/(legacy->slot+".scop")));
    }
    CHECK(publish(endurance,*next,image));
    CHECK(fs::exists(endurance/(previous->slot+".scop"))&&verify_export(endurance,*next));
    // Check > two full cache capacities. No generated pair leaks quota;
    // unknown/corrupt/hardlink pin remain untouched, no current overwrite.
    for(std::uint32_t gen=26;gen<=80;++gen){const auto current=save_name(gen);CHECK(current&&publish(endurance,*current,image)&&discover(endurance)&&same(*discover(endurance),*current));}
    auto usage=cache_usage(endurance,*save_name(80));CHECK(usage&&usage->images<=max_exports&&usage->labels<=max_exports);
    CHECK(fs::exists(unknown)&&fs::exists(endurance/(corrupt->slot+".scop"))&&fs::exists(endurance/(corrupt->slot+".baseline")));
    CHECK(!fs::exists(endurance/(legacy->slot+".scop"))&&!fs::exists(endurance/(legacy->slot+".baseline")));
    CHECK(!fs::exists(endurance/(interrupted->slot+".baseline"))&&!fs::exists(endurance/(interrupted->slot+".retired")));
    if(!pin_error)CHECK(fs::exists(pin)&&fs::equivalent(pin,pin_copy));
    CHECK(fs::exists(saves/"quicksave.scop"));
    // Prior-process or opaque entries lack same-epoch legacy retirement.
    const auto other_epoch=save_name(81,1);CHECK(other_epoch&&publish(endurance,*other_epoch,image));
    const auto no_legacy=save_name(80);CHECK(no_legacy&&fs::exists(endurance/(no_legacy->slot+".retired"))&&fs::remove(endurance/(no_legacy->slot+".retired")));
    for(std::uint32_t gen=82;gen<=112;++gen){const auto current=save_name(gen,1);CHECK(current&&publish(endurance,*current,image));}
    CHECK(fs::exists(endurance/(no_legacy->slot+".scop"))&&fs::exists(endurance/(no_legacy->slot+".baseline")));
    // Pure compact-receipt codec/lookup fixture. No actual native writer or
    // private member credentials are invented. The historical lookup alone
    // is never authority; native Target independently proves closed group.
    namespace archive=remote_common_archive;
    const auto archive_parent=temp/"archive-fixture";
    CHECK(remote_checkpoint::cache_detail::make_private_directory(archive_parent));
    const auto archive_transfer=archive_parent/"transfer";
    CHECK(remote_checkpoint::cache_detail::make_private_directory(archive_transfer));
    const auto archive_campaign=initialize(archive_transfer);CHECK(archive_campaign&&claim(archive_transfer,*archive_campaign));
    CHECK(menu_host_route::no_private_members(archive_transfer));
    const auto archive_manifest=describe(profile,world,*archive_campaign,base);CHECK(archive_manifest);
    auto archived_a=personal::bind_guest(profile,*archive_campaign,{331,332});
    auto archived_b=personal::bind_guest(profile,*archive_campaign,{333,334});CHECK(archived_a&&archived_b);
    pending_inventory::Members archived_group{{*archived_a,1,personal::managed_armed_starter()},{*archived_b,1,personal::managed_armed_starter()}};
    const archive::Receipt receipt{*archive_manifest,checkpoint_digest::sha256(image->bytes.data(),image->bytes.size()),archive::group_digest(*archive_manifest,archived_group)};
    CHECK(archive::matches_group(receipt,archived_group));
    auto reordered_group=archived_group;std::reverse(reordered_group.begin(),reordered_group.end());CHECK(archive::matches_group(receipt,reordered_group));
    auto rewritten_group=archived_group;rewritten_group[0].state.items.front().rounds=1;CHECK(!archive::matches_group(receipt,rewritten_group));
    rewritten_group=archived_group;rewritten_group.pop_back();CHECK(!archive::matches_group(receipt,rewritten_group));
    rewritten_group=archived_group;rewritten_group[1]=rewritten_group[0];CHECK(!archive::matches_group(receipt,rewritten_group));
    const auto encoded=archive::encode(receipt);CHECK(!encoded.empty()&&archive::decode(encoded)&&same(archive::decode(encoded)->package,*archive_manifest));
    for(std::size_t n=0;n<encoded.size();++n)CHECK(!archive::decode(Bytes(encoded.begin(),encoded.begin()+n)));
    auto foreign_receipt=encoded;foreign_receipt[4]=2;CHECK(!archive::decode(foreign_receipt));
    CHECK(!archive::remember(archive_transfer,*archive_manifest,image,save_world_witness::Proof{})); // no real native writer
    CHECK(!archive::lookup_selected(archive_transfer,*archive_manifest,image->bytes));
    auto legacy_receipt=archive::inspect_selected(archive_transfer,*archive_manifest,image->bytes);
    CHECK(legacy_receipt.absent&&!legacy_receipt.receipt&&legacy_receipt.image==receipt.image);
    // Deliberately inject only fixture metadata to exercise private lookup
    // with an already absent disposable transfer pair; never activate/load.
    const auto archive_dir=archive::directory(archive_transfer,true);CHECK(archive_dir);
    // Loss of the personal root must not turn a previously enrolled group
    // into the initial single-player host path (even an interrupted archive).
    CHECK(!fs::exists(archive_parent/"oxrmp-personal-v1"));
    CHECK(!menu_host_route::no_private_members(archive_transfer));
    const auto archive_leaf=archive::name(receipt.image);CHECK(archive::receipt_name(archive_leaf));
    const auto abandoned=archive::receipt_stage(*archive_dir,archive_leaf,0);
    const auto interrupted_next=archive::receipt_stage(*archive_dir,archive_leaf,1);
    CHECK(io::make_private_leaf(abandoned)&&io::make_private_leaf(interrupted_next));
    const Bytes partial_receipt{0x6f,0x78};{std::ofstream f(abandoned/"payload",std::ios::binary);
        f.write(reinterpret_cast<const char*>(partial_receipt.data()),partial_receipt.size());}
    const auto unresolved=archive::inspect_digest(archive_transfer,receipt.image);
    CHECK(!unresolved.absent&&!unresolved.receipt&&unresolved.image==receipt.image);
    CHECK(!archive::remember(archive_transfer,*archive_manifest,image,save_world_witness::Proof{}));
    {
        const io::PublishLock locked(*archive_dir);CHECK(locked);
        CHECK(archive::write_receipt(*archive_dir,archive_leaf,encoded,locked));
        CHECK(!archive::write_receipt(*archive_dir,archive_leaf,foreign_receipt,locked)); // no replacement
    }
    CHECK(io::equal_bytes(abandoned/"payload",partial_receipt)&&fs::is_empty(interrupted_next));
    CHECK(!fs::exists(archive::receipt_stage(*archive_dir,archive_leaf,2)));
    CHECK(!fs::exists(archive_transfer/(archive_manifest->slot+".scop"))&&!fs::exists(archive_transfer/(archive_manifest->slot+".baseline")));
    const auto found=archive::lookup_selected(archive_transfer,*archive_manifest,image->bytes);
    CHECK(found&&archive::same_image(*found,receipt));
    {
        // The archive is independent of the disposable cache reader lock.
        // This fixture proves the local byte-selection stage only; the
        // real Target still requires verified credentials and closed group.
        const io::CacheUseLock reclaimer(archive_transfer,true);CHECK(reclaimer);
        CHECK(!io::CacheUseLock(archive_transfer,false));
        const auto archived_bytes=remote_manual_load::select_saved_image(*archive_manifest,archive_transfer,image->bytes);
        CHECK(archived_bytes&&archived_bytes->archive&&archived_bytes->image->bytes==image->bytes&&
              archive::same_image(*archived_bytes->archive,receipt));
    }
    const auto verified=archive::inspect_selected(archive_transfer,*archive_manifest,image->bytes);
    CHECK(!verified.absent&&verified.receipt&&archive::same_image(*verified.receipt,receipt));
    const personal::CheckpointKey loaded_key{base.level,base.receipt,base.byte_count};
    const auto cold_receipt=[&](const checkpoint_digest::Digest& digest,const pending_inventory::Members* closed){
        return archive::continue_receipt_matches(archive_transfer,digest,profile,*archive_campaign,world,loaded_key,closed);
    };
    CHECK(cold_receipt(receipt.image,&archived_group)&&cold_receipt(receipt.image,&reordered_group));
    CHECK(!cold_receipt(receipt.image,&rewritten_group)&&!cold_receipt(receipt.image,nullptr));
    auto damaged_group=archived_group;damaged_group.front().state.items.front().rounds=1;
    CHECK(!cold_receipt(receipt.image,&damaged_group));
    auto shifted_key=loaded_key;++shifted_key.level;
    CHECK(!archive::continue_receipt_matches(archive_transfer,receipt.image,profile,*archive_campaign,world,shifted_key,&archived_group));
    auto edited=image->bytes;edited.back()^=1;CHECK(!archive::lookup_selected(archive_transfer,*archive_manifest,edited));
    auto other_manifest=*archive_manifest;other_manifest.campaign=*id;CHECK(!archive::lookup_selected(archive_transfer,other_manifest,image->bytes));
    const auto foreign=archive::inspect_selected(archive_transfer,other_manifest,image->bytes);
    CHECK(!foreign.absent&&!foreign.receipt); // present receipt from another campaign is not legacy
    const auto absent_edit=archive::inspect_selected(archive_transfer,*archive_manifest,edited);
    CHECK(absent_edit.absent&&!absent_edit.receipt);
    CHECK(cold_receipt(absent_edit.image,nullptr)); // this gate alone grants nothing for legacy/no receipt
    // A foreign regular file at the stage name is not adoptable. Exhaustion
    // of all ordinary private stages is equally fail-closed, without mutation.
    const auto edited_leaf=archive::name(absent_edit.image);
    {
        const io::PublishLock locked(*archive_dir);CHECK(locked);
        const auto sentinel_stage=archive::receipt_stage(*archive_dir,edited_leaf,0);
        {std::ofstream f(sentinel_stage);f<<"unrelated";}
        CHECK(!archive::inspect_digest(archive_transfer,absent_edit.image).absent);
        CHECK(!archive::write_receipt(*archive_dir,edited_leaf,encoded,locked));
        CHECK(fs::is_regular_file(sentinel_stage)&&fs::remove(sentinel_stage)); // fixture-owned sentinel
        for(unsigned n=0;n<archive::receipt_stages;++n)CHECK(io::make_private_leaf(archive::receipt_stage(*archive_dir,edited_leaf,n)));
        CHECK(!archive::write_receipt(*archive_dir,edited_leaf,encoded,locked)&&!fs::exists(*archive_dir/edited_leaf));
    }
    CHECK(!archive::inspect_digest(archive_transfer,absent_edit.image).absent);
    CHECK(!remote_manual_load::select_saved_image(*archive_manifest,archive_transfer,edited));
    CHECK(!cold_receipt(absent_edit.image,&archived_group)); // interrupted positive evidence is not legacy
    CHECK(archive::lookup_selected(archive_transfer,*archive_manifest,image->bytes));
    auto same_bytes_another_edition=*archive_manifest;++same_bytes_another_edition.base.generation;same_bytes_another_edition.slot=name(same_bytes_another_edition.base);
    CHECK(archive::same_image(receipt,{same_bytes_another_edition,receipt.image,receipt.group}));
    CHECK(!io::write(*archive_dir,archive_leaf,encoded)); // immutable no-clobber
    // Numeric host epoch evidence only. The historical fixture contributes
    // ordering even after transfer eviction, but no network or game role.
    const host_epoch::Scope old_scope{archive_transfer,*archive_campaign,world,profile.manifest};
    auto owner=host_epoch::Owner::acquire(old_scope);CHECK(owner&&owner->has_history()&&!owner->issue_initial(1));
    CHECK(!host_epoch::Owner::acquire(old_scope)); // a competing process/owner cannot allocate here
    const auto first_epoch=owner->reserve(1);CHECK(first_epoch&&*first_epoch>base.epoch&&owner->current(old_scope,*first_epoch));
    const auto epoch_root=archive_parent/"host-epochs-v1";
    CHECK(fs::exists(epoch_root/host_epoch::name(*first_epoch)));
    owner.reset();
    // A cold host can still resume after valid interrupted publication stages
    // outnumber cached editions. They must never turn into history or be deleted.
    fs::path retained_stage;
    for(unsigned i=1;i<=max_exports;++i){
        auto edition=archive_manifest->base;edition.generation=i;
        for(const auto* suffix:{".scop.writing",".baseline.writing",".retired.writing",".scop.writing.1",".baseline.writing.1"}){
            retained_stage=archive_transfer/(name(edition)+suffix);
            CHECK(io::make_private_leaf(retained_stage));
        }
    }
    const auto crowded=cache_usage(archive_transfer,*archive_manifest);
    CHECK(crowded&&crowded->labels==0&&crowded->images==0);
    owner=host_epoch::Owner::acquire(old_scope);CHECK(owner&&owner->has_history()&&fs::is_directory(retained_stage));
    const auto second_epoch=owner->reserve(0);CHECK(second_epoch&&*second_epoch>*first_epoch&&owner->current(old_scope,*second_epoch));
    CHECK(fs::exists(epoch_root/host_epoch::name(*first_epoch))&&fs::exists(epoch_root/host_epoch::name(*second_epoch)));
    owner.reset();
    // A partial atomic writer directory is not a committed epoch; its
    // generated numeric name also may never be reused after interruption.
    const auto interrupted_epoch=*second_epoch+2;
    CHECK(io::make_private_leaf(epoch_root/(host_epoch::name(interrupted_epoch)+".writing")));
    owner=host_epoch::Owner::acquire(old_scope);CHECK(owner);
    const auto after_interrupted=owner->reserve(0);CHECK(after_interrupted&&*after_interrupted>interrupted_epoch);
    owner.reset();
    auto foreign_scope=old_scope;foreign_scope.campaign=*id;CHECK(!host_epoch::Owner::acquire(foreign_scope));
    CHECK(io::write(epoch_root,host_epoch::name(*after_interrupted+1),Bytes{1,2,3}));
    CHECK(!host_epoch::Owner::acquire(old_scope)); // no lower inferred floor after a malformed committed file
    // Every normal stage for edited_leaf was intentionally occupied above.
    // Inject the malformed committed fixture without reusing any of them.
    CHECK(io::write_staged(*archive_dir,edited_leaf,*archive_dir/"fixture-malformed.writing",Bytes{1,2,3},false));
    CHECK(fs::is_empty(archive::receipt_stage(*archive_dir,edited_leaf,0)));
    const auto broken=archive::inspect_selected(archive_transfer,*archive_manifest,edited);
    CHECK(!cold_receipt(absent_edit.image,&archived_group));
    CHECK(!broken.absent&&!broken.receipt); // present malformed receipt cannot use hot cache legacy path
    std::cout<<"local host package: exact current offer, consistent metadata, one-way quarantined bytes, no stock guest slot or overwrites\n";
}
