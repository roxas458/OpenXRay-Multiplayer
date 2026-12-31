#include "remote_checkpoint_import.hpp"
#include "remote_host_campaign.hpp"
#include <iostream>
using namespace oxrmp;
namespace r=remote_checkpoint;namespace fs=std::filesystem;
#define CHECK(x) do{if(!(x)){std::cerr<<"remote checkpoint import line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
void le(r::Bytes& b,std::uint64_t x,unsigned n){while(n--){b.push_back(static_cast<std::uint8_t>(x));x>>=8;}}
void chunk(r::Bytes& b,std::uint32_t tag,const r::Bytes& data){le(b,tag,4);le(b,data.size(),4);b.insert(b.end(),data.begin(),data.end());}
r::Bytes source(const party_profile::World& world,personal::Guid campaign){
    // Synthetic stock-format root only: no retail assets or game execution.
    r::Bytes raw,spawn,name{'a','l','l',0},objects,time;
    le(name,world.spawn[0],8);le(name,world.spawn[1],8);chunk(spawn,0,name);chunk(spawn,1,{0,0,0,0});
    chunk(raw,0,{7,0,0,0});chunk(raw,1,spawn);
    le(objects,1,4);le(objects,2,2);le(objects,1,2);le(objects,2,2);le(objects,0,2);chunk(raw,2,objects);
    le(time,1,8);le(time,0x3f800000,4);le(time,0x3f800000,4);chunk(raw,5,time);chunk(raw,9,{0});
    const auto marked=dropin_lineage::encode(campaign);chunk(raw,dropin_lineage::tag,r::Bytes(marked.begin(),marked.end()));
    return raw;
}
int main(){
    const party_profile::World world{{11,12},{21,22}};const personal::Guid campaign{31,32};
    const auto raw=source(world,campaign);CHECK(r::detail::source_matches(raw,world,campaign,static_cast<std::uint32_t>(raw.size())));
    auto foreign=world;foreign.spawn[0]++;CHECK(!r::detail::source_matches(raw,foreign,campaign,raw.size()));
    CHECK(!r::detail::source_matches(raw,world,{31,33},raw.size()));
    auto cut=raw;cut.pop_back();CHECK(!r::detail::source_matches(cut,world,campaign,cut.size()));
    CHECK(!r::detail::source_matches(raw,world,campaign,raw.size()+1));
    namespace ga=managed_guest_attribution;
    const ga::Target target{9,10,11,12,13,14,15,16,17,2,18};
    auto with_graph=raw;chunk(with_graph,ga::chunk_tag,ga::encode({{world,campaign},{{1,{71,72},target,.8f,.7f,true}}}));
    CHECK(r::detail::source_matches(with_graph,world,campaign,with_graph.size()));
    foreign=world;foreign.graph[0]++;CHECK(!r::detail::source_matches(with_graph,foreign,campaign,with_graph.size()));
    // Opaque stock-header fixture is deliberately not decompressed. Only
    // actual safe xrCore output may be accepted by production stage().
    r::Bytes image;le(image,UINT32_MAX,4);le(image,7,4);le(image,raw.size(),4);image.insert(image.end(),raw.size()/2,0x44);
    checkpoint_file::Header h{};CHECK(r::detail::header_ok(image,h));
    auto bad=image;bad[4]=6;CHECK(!r::detail::header_ok(bad,h));
    bad=image;bad[8]=bad[9]=bad[10]=bad[11]=0;CHECK(!r::detail::header_ok(bad,h));
    bad=image;bad[8]=0xff;bad[9]=0xff;bad[10]=0xff;bad[11]=0x7f;CHECK(!r::detail::header_ok(bad,h));
    CHECK(!r::detail::verify_source(image,world,campaign,nullptr));
    // Exact private owned leaf commit and cleanup; a stock sibling and an
    // existing prior complete import are never overwritten or removed.
    const auto root=fs::temp_directory_path()/("oxrmp-remote-fixture-"+r::detail::new_session_name());
    CHECK(r::io::make_private_leaf(root));
    struct Cleanup{fs::path d;~Cleanup(){std::error_code e;fs::remove_all(d,e);}} cleanup{root};
    const auto cache=root/"private",saves=root/"saves";
    CHECK(r::cache_detail::make_private_directory(cache)&&r::io::make_private_leaf(saves)&&r::io::separate(cache,saves));
    CHECK(r::cache_detail::private_directory(cache,true));
    {
        // Fresh installation: the engine has not created the saves folder yet.
        const auto fresh=root/"fresh-saves";
        CHECK(!fs::exists(fresh)&&r::io::ensure_save_dir(fresh)&&fs::is_directory(fresh));
        CHECK(r::io::ensure_save_dir(fresh)&&r::io::separate(cache,fresh));
        CHECK(!r::io::ensure_save_dir(root/"absent"/"savedgames")&&!fs::exists(root/"absent")); // one leaf only
        {std::ofstream f(root/"not-a-folder");f.put('x');}
        CHECK(!r::io::ensure_save_dir(root/"not-a-folder")&&fs::is_regular_file(root/"not-a-folder"));
        CHECK(!r::io::ensure_save_dir("oxrmp-relative-saves")&&!fs::exists("oxrmp-relative-saves"));
#if defined(_WIN32)
        // The guest's actual first step: a join must not require an earlier save.
        const auto unsaved=root/"guest-saves";
        CHECK(!fs::exists(unsaved)&&r::cache_root(unsaved)&&fs::is_directory(unsaved));
        // Host enrollment creates it too, but a read-only lookup never does.
        const char* step=nullptr;const auto enrolling=root/"host-saves";
        CHECK(!remote_host_campaign::detail::root(enrolling,false,step)&&!fs::exists(enrolling));
        CHECK(remote_host_campaign::detail::root(enrolling,true,step)&&fs::is_directory(enrolling));
#endif
    }
    CHECK(!r::cache_detail::make_private_directory(cache));
    const auto host=cache/remote_host_campaign::leaf(campaign);
    CHECK(r::cache_detail::make_private_directory(host));
    CHECK(remote_host_campaign::detail::within_limit(cache));
    const auto transfer=host/"transfer";
    CHECK(r::cache_detail::make_private_directory(transfer)&&r::io::separate(transfer,saves));
    const auto scope=remote_host_campaign::scope_record(campaign,world,"test");
    CHECK(r::io::write(host,"campaign.scope",scope)&&remote_host_campaign::exact_scope(host,scope));
    CHECK(r::io::write(transfer,"campaign.id",dropin_local::format::id(campaign)));
    CHECK(dropin_local::marker(transfer)==campaign&&!dropin_local::seeded(transfer));
    CHECK(dropin_local::claim(transfer,campaign)&&dropin_local::seeded_exact(transfer,campaign));
    CHECK(!dropin_local::seeded_exact(transfer,{31,33}));
    fs::remove_all(host);
    const r::Bytes solo{9,8,7};CHECK(r::io::write(saves,"solo.scop",solo));
    const auto area=cache/"oxrmp-remote-checkpoints-v1";CHECK(r::cache_detail::make_private_directory(area)&&r::detail::room(area,image.size()));
    // Distinct same-account game processes cannot replace the shared cache
    // publisher. Separate file handles model the actual OS lock: release
    // the first only on the next live check (after one refused attempt).
    {
        auto first_owner=std::make_unique<r::io::PublishLock>(area);CHECK(*first_owner);
        r::io::PublishLock overlapping(area);CHECK(!overlapping);
        unsigned checks=0;r::ImportError why=r::ImportError::none;
        auto second_owner=r::detail::wait_publish(area,saves,[&]{
            if(++checks==2)first_owner.reset();return true;
        },&why);
        CHECK(second_owner&&second_owner->owns(area)&&!first_owner&&checks>=3&&why==r::ImportError::none);
    }
    {
        r::io::PublishLock current_owner(area);CHECK(current_owner);
        unsigned checks=0;r::ImportError why=r::ImportError::none;
        auto cancelled=r::detail::wait_publish(area,saves,[&]{return ++checks==1;},&why);
        CHECK(!cancelled&&why==r::ImportError::changed&&checks==2&&current_owner.owns(area));
    }
    {
        unsigned checks=0;r::ImportError why=r::ImportError::none;
        auto expired=r::detail::wait_publish(area,saves,[&]{return ++checks==1;},&why);
        CHECK(!expired&&why==r::ImportError::changed&&checks==2);
        r::io::PublishLock recovered(area);CHECK(recovered); // no lock leaked on expired proof
    }
    {
        const auto lockfile=area/"publish.lock";
        {std::ofstream f(lockfile,std::ios::binary|std::ios::trunc);f.put('x');}
        unsigned checks=0;r::ImportError why=r::ImportError::none;
        CHECK(!r::detail::wait_publish(area,saves,[&]{++checks;return true;},&why));
        CHECK(why==r::ImportError::disk&&checks==1&&fs::file_size(lockfile)==1);
        CHECK(fs::remove(lockfile)); // synthetic corrupt fixture, never production cleanup
    }
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"fixture"),wire_version};
    const bootstrap::BaselineId base{1,campaign_level_id(profile.adapter),checkpoint_file::fingerprint(image.data(),image.size()),image.size(),1};
    const auto manifest=dropin_local::describe(profile,world,campaign,base);CHECK(manifest);
    const auto marker=dropin_local::format::id(campaign),metadata=dropin_local::format::encode(*manifest);
    const auto first=area/r::detail::new_session_name();CHECK(r::detail::session_name(first.filename().string())&&r::io::make_private_leaf(first));
    {
        r::detail::Attempt attempt(first);
        CHECK(!attempt.write("../solo.scop",image));
        CHECK(attempt.write("campaign.id",marker)&&attempt.write("lineage.claim",marker)&&dropin_local::seeded(first));
        CHECK(attempt.write(manifest->slot+".scop",image)&&attempt.write(manifest->slot+".baseline",metadata));
        CHECK(!dropin_local::detail::discover_unlocked(first)); // incomplete never visible
        CHECK(attempt.write("candidate.bin",metadata));
        CHECK(!attempt.write("candidate.bin",{1,2,3})); // no replacement
        const auto candidate=dropin_local::detail::discover_unlocked(first);CHECK(candidate&&dropin_local::same(*candidate,*manifest));
        attempt.keep();
    }
    CHECK(r::detail::room(area,image.size())&&r::io::equal_bytes(first/"candidate.bin",metadata)&&r::io::equal_bytes(saves/"solo.scop",solo));
    const auto interrupted=area/r::detail::new_session_name();CHECK(r::io::make_private_leaf(interrupted));
    {
        r::detail::Attempt attempt(interrupted);
        CHECK(attempt.write("campaign.id",marker)&&attempt.write("lineage.claim",marker)&&attempt.write(manifest->slot+".scop",image));
        CHECK(!dropin_local::detail::discover_unlocked(interrupted));
    }
    CHECK(!fs::exists(interrupted)&&r::io::equal_bytes(first/"candidate.bin",metadata)&&r::io::equal_bytes(saves/"solo.scop",solo));
    // Model the previous process dying *inside* its write_staged leaf,
    // before destructors run. A new fully independent import may proceed;
    // the partial bytes are charged to quota but never consumed or removed.
    const auto crashed=area/r::detail::new_session_name();
    CHECK(r::cache_detail::make_private_directory(crashed));
    const auto stage=crashed/(manifest->slot+".scop.writing");
    // Use the very same owner/protected DACL as the native import writer.
    CHECK(r::cache_detail::make_private_directory(stage));
    CHECK(r::cache_detail::private_directory(stage,true));
    CHECK(r::detail::interrupted_import_bytes(stage)==0);
    CHECK(r::detail::room(area,image.size()));
    const r::Bytes partial{1,2,3};
    {std::ofstream f(stage/"payload",std::ios::binary);f.write(reinterpret_cast<const char*>(partial.data()),partial.size());}
    CHECK(r::detail::interrupted_import_bytes(stage)==partial.size()&&r::detail::room(area,image.size()));
    CHECK(!dropin_local::detail::discover_unlocked(crashed)&&r::io::equal_bytes(stage/"payload",partial));
    const auto second=crashed/"candidate.bin.writing";CHECK(r::io::make_private_leaf(second));
    CHECK(!r::detail::room(area,image.size())&&fs::remove(second)); // only one in-flight write
    {std::ofstream f(stage/"foreign");f.put('x');}
    CHECK(!r::detail::room(area,image.size())&&fs::remove(stage/"foreign"));
    const auto unknown=crashed/"local.scop.writing";fs::rename(stage,unknown);
    CHECK(!r::detail::room(area,image.size()));fs::rename(unknown,stage);
    const auto meta_stage=crashed/"campaign.id.writing";fs::rename(stage,meta_stage);
    {std::ofstream f(meta_stage/"payload",std::ios::binary);f.seekp(24);f.put('x');}
    CHECK(!r::detail::room(area,image.size())&&fs::file_size(meta_stage/"payload")==25);
    CHECK(r::io::equal_bytes(first/"candidate.bin",metadata)&&r::io::equal_bytes(saves/"solo.scop",solo));
    CHECK(!r::detail::session_name("../saves")&&!r::detail::session_name("session-bad"));
    std::cout<<"REMOTE_CHECKPOINT_IMPORT_OK synthetic bounded stock facts and isolated commit marker, no native loader\n";
}
