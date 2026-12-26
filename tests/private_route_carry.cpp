#include "personal_route_carry.hpp"
#include <chrono>
#include <iostream>
using namespace oxrmp;
namespace pr=personal_route_carry;namespace p=personal;namespace pc=personal_checkpoint_native;namespace fs=std::filesystem;
#define CHECK(x) do{if(!(x)){std::cerr<<"private route carry line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    const auto root=fs::temp_directory_path()/("oxrmp-route-carry-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    CHECK(dropin_local::io::make_private_leaf(root));struct Clean{fs::path d;~Clean(){std::error_code e;fs::remove_all(d,e);}}clean{root};
    auto profiles=root/"private",saves=root/"stock-saves";CHECK(dropin_local::io::make_private_leaf(profiles)&&dropin_local::io::make_private_leaf(saves));
    const party_profile::World world{{11,12},{13,14}};const p::Guid campaign{15,16};
    const Profile from{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"route"),wire_version};
    auto to=from;to.adapter="openxray16:jupiter";
    auto a=p::bind_guest(from,campaign,{21,22}),b=p::bind_guest(from,campaign,{23,24}),c=p::bind_guest(from,campaign,{25,26});CHECK(a&&b&&c);
    p::Store store(profiles);for(const auto* k:{&*a,&*b,&*c})CHECK(store.join(*k,p::Arrival::first).status==p::Status::created);
    const p::CheckpointKey source_key{campaign_level_id(from.adapter),111,500};
    std::vector<p::CheckpointMember> previous{{*a,1,p::starter()},{*b,1,p::starter()},{*c,1,p::starter()}};
    CHECK(store.seal_checkpoint(from,campaign,source_key,previous).status==p::Status::created);
    // Snapshot may contain new owner-authorized live changes since the source
    // save: all participants and their exact current state must travel.
    auto changed=previous;changed[0].state.items[2].kind=p::Kind::antirad; // exact authored guest reward
    ++changed[1].state.items[3].count;--changed[2].state.items[3].count;
    changed[2].state.items[0].condition=750; // separate offline member's personal state
    const auto expected=changed;
    pc::Capture capture{pc::CaptureState::captured,from,campaign,changed};
    const pr::Owner source{from,world,campaign,51,3,0,0};
    const pr::Target destination{to,42,99,{3,5,7},{0,1,0}};
    pr::Route route{source,source_key,destination,501,61,1};
    bool frozen=true,exact_route=true,loaded=true,scene=true;
    auto source_witness=[&](const pr::Route&,const pc::Capture&){return frozen&&exact_route;};
    auto writer_witness=[&](const pr::Route&,const pr::Arrival&){return exact_route;};
    auto load_witness=[&](const pr::Route&,const pr::Loaded&){return loaded;};
    auto scene_witness=[&](const pr::Route&,const pr::Owner&){return scene;};
    const auto image=[&](const std::string& body){checkpoint_file::Header h{UINT32_MAX,7,128};return party_disk::capture(h.data(),body.data(),body.size());};
    const auto publish=[&](const pr::Route& r,const party_disk::Pinned& bytes){checkpoint_file::Header h{};std::memcpy(h.data(),bytes->bytes.data(),sizeof(h));return checkpoint_file::publish(saves,pr::slot_name(r),h,bytes->bytes.data()+sizeof(h),bytes->bytes.size()-sizeof(h));};
    const auto arrival_key=[&](const party_disk::Pinned& bytes){return p::CheckpointKey{campaign_level_id(to.adapter),bytes->receipt,bytes->bytes.size()};};
    pr::Gate gate(profiles,saves);
    auto incomplete=capture;incomplete.members.pop_back();CHECK(!gate.prepare(route,incomplete,source_witness));
    auto duplicate=capture;duplicate.members[2]=duplicate.members[0];CHECK(!gate.prepare(route,duplicate,source_witness));
    auto stale=capture;++stale.members[1].expected_revision;CHECK(!gate.prepare(route,stale,source_witness));
    auto old=route;old.baseline.receipt++;CHECK(!gate.prepare(old,capture,source_witness));
    auto mixed=route;mixed.source.ready=1;CHECK(!gate.prepare(mixed,capture,source_witness));
    auto wrong=route;wrong.target.profile=from;CHECK(!gate.prepare(wrong,capture,source_witness));
    wrong=route;wrong.source.world.graph[0]++;CHECK(!gate.prepare(wrong,capture,source_witness));
    frozen=false;CHECK(!gate.prepare(route,capture,source_witness));frozen=true;
    auto ticket=gate.prepare(route,capture,source_witness);CHECK(ticket&&!gate.prepare(route,capture,source_witness));
    CHECK(gate.cancel_before_writer(*ticket,source_witness)); // unchanged source and no exclusive file
    CHECK(!gate.cancel_before_writer(*ticket,source_witness));
    auto collision=route;collision.transaction=2;const auto old_image=image("old exclusive save");CHECK(old_image&&publish(collision,old_image));
    CHECK(!gate.prepare(collision,capture,source_witness)); // cannot repurpose an old slot
    auto missing_route=route;missing_route.transaction=3;
    ticket=gate.prepare(missing_route,capture,source_witness);CHECK(ticket);
    const auto no_file=image("not a verified writer");CHECK(no_file);
    CHECK(!gate.seal_arrival(*ticket,{missing_route,pr::slot_name(missing_route),no_file},writer_witness));
    CHECK(store.load_checkpoint(to,campaign,arrival_key(no_file)).status==p::Status::missing);
    CHECK(!gate.cancel_before_writer(*ticket,source_witness)); // failed transaction cannot silently thaw
    // Separate actual route/owner permit; a foreign ticket never resolves here.
    pr::Gate good(profiles,saves);route.transaction=4;
    auto permit=good.prepare(route,capture,source_witness);CHECK(permit);
    changed[0].state.items.clear();capture.members=changed; // frozen copy must not depend on caller's mutable vector
    const auto stock=image("exact marked exclusive native arrival bytes fixture");CHECK(stock&&publish(route,stock));
    const pr::Arrival actual{route,pr::slot_name(route),stock};
    CHECK(!good.seal_arrival(*ticket,actual,writer_witness));
    CHECK(good.seal_arrival(*permit,actual,writer_witness));
    CHECK(!good.seal_arrival(*permit,actual,writer_witness));
    const auto key=arrival_key(stock);const auto dest=store.load_checkpoint(to,campaign,key);
    CHECK(dest.status==p::Status::restored&&dest.members.size()==3);
    for(unsigned n=0;n<3;++n)CHECK(dest.members[n].key.player()==expected[n].key.player()&&dest.members[n].state==expected[n].state&&dest.members[n].expected_revision==1);
    const auto prior=store.load_checkpoint(from,campaign,source_key);CHECK(prior.status==p::Status::restored&&prior.members.size()==3);
    for(const auto& row:prior.members)CHECK(row.state==p::starter());
    for(const auto* k:{&*a,&*b,&*c})CHECK(store.join(*k,p::Arrival::returning).record->state==p::starter()); // no sequential profile rewrite
    const pr::Owner at{to,world,campaign,52,1,0,0};
    CHECK(!good.capture_for_writer(*permit,at,scene_witness)); // a verified arrival file is not a loaded destination
    CHECK(!good.pin_input(*ticket,actual.slot)&&!good.pin_input(*permit,"unrelated"));
    const auto pinned=good.pin_input(*permit,actual.slot);
    CHECK(pinned==stock&&!good.pin_input(*permit,actual.slot));
    CHECK(good.load_input(*permit,actual.slot,pinned->bytes.data(),pinned->bytes.size()));
    const pr::Loaded facts{to,world,campaign,key,0,42,99};
    CHECK(good.stock_loaded(*permit,facts,load_witness));
    auto carry=good.capture_for_writer(*permit,at,scene_witness);CHECK(carry&&carry->state==pc::CaptureState::captured&&carry->profile.adapter==to.adapter&&carry->members.size()==3);
    for(unsigned n=0;n<3;++n)CHECK(carry->members[n].state==expected[n].state);
    CHECK(!good.capture_for_writer(*permit,at,scene_witness)); // one-shot to actual new writer, no Ready/gear admission here
    // Composition with the existing save gate: destination state still needs
    // the actual NEW host writer proof, not just its verified arrival file.
    pc::Gate next_writer;static pc::Capture staged;static bool finished=false;staged=*carry;
    CHECK(next_writer.install(+[](){return staged;},+[](bool ok){finished=ok;}));
    const p::CheckpointKey next_key{key.level,key.receipt+1,812};next_writer.begin();
    CHECK(!next_writer.seal(profiles,to,campaign,next_key,false));next_writer.finish(false);
    CHECK(!finished&&store.load_checkpoint(to,campaign,next_key).status==p::Status::missing);
    next_writer.begin();CHECK(next_writer.seal(profiles,to,campaign,next_key,true));next_writer.finish(true);CHECK(finished);
    const auto next_group=store.load_checkpoint(to,campaign,next_key);CHECK(next_group.status==p::Status::restored&&next_group.members.size()==3);
    for(unsigned n=0;n<3;++n)CHECK(next_group.members[n].state==expected[n].state);
    // A changed target native writer or altered load input never becomes a
    // valid route, even with an independently valid checkpoint sidecar.
    pc::Capture clean_capture{pc::CaptureState::captured,from,campaign,expected};
    pr::Gate wrong_write(profiles,saves);route.transaction=5;auto wt=wrong_write.prepare(route,clean_capture,source_witness);CHECK(wt);
    const auto other=image("unagreed destination fixture");CHECK(other&&publish(route,other));auto foreign_write=route;++foreign_write.target.graph;
    CHECK(!wrong_write.seal_arrival(*wt,{foreign_write,pr::slot_name(route),other},writer_witness));
    CHECK(!wrong_write.seal_arrival(*wt,{route,pr::slot_name(route),other},writer_witness));
    CHECK(store.load_checkpoint(to,campaign,arrival_key(other)).status==p::Status::missing);
    pr::Gate wrong_load(profiles,saves);route.transaction=6;wt=wrong_load.prepare(route,clean_capture,source_witness);CHECK(wt);
    const auto good_file=image("arrival exact source but wrong load input");CHECK(good_file&&publish(route,good_file));
    CHECK(wrong_load.seal_arrival(*wt,{route,pr::slot_name(route),good_file},writer_witness));
    CHECK(wrong_load.pin_input(*wt,pr::slot_name(route))==good_file);
    auto altered=good_file->bytes;altered.back()^=1;CHECK(!wrong_load.load_input(*wt,pr::slot_name(route),altered.data(),altered.size()));
    CHECK(!wrong_load.load_input(*wt,pr::slot_name(route),good_file->bytes.data(),good_file->bytes.size())&&!wrong_load.capture_for_writer(*wt,at,scene_witness));
    // A successful stock arrival still does not authorize Ready promotion,
    // same old owner session or a different actual destination scene. A
    // submitted mismatched real owner is terminal, not a pending permission.
    for(unsigned n=0;n<3;++n){
        pr::Gate wrong_scene(profiles,saves);route.transaction=7+n;wt=wrong_scene.prepare(route,clean_capture,source_witness);CHECK(wt);
        const auto verified=image("wrong ready-owner fixture "+std::to_string(n));CHECK(verified&&publish(route,verified));
        CHECK(wrong_scene.seal_arrival(*wt,{route,pr::slot_name(route),verified},writer_witness));
        CHECK(wrong_scene.pin_input(*wt,pr::slot_name(route))==verified);
        CHECK(wrong_scene.load_input(*wt,pr::slot_name(route),verified->bytes.data(),verified->bytes.size()));
        CHECK(wrong_scene.stock_loaded(*wt,{to,world,campaign,arrival_key(verified),0,42,99},load_witness));
        auto bad=at;if(n==0)bad.session=source.session;if(n==1)bad.ready=1;if(n==2)scene=false;
        CHECK(!wrong_scene.capture_for_writer(*wt,bad,scene_witness));scene=true;
        CHECK(!wrong_scene.capture_for_writer(*wt,at,scene_witness));
    }
    // Independent revision changes after freeze cannot cause a partial target
    // group. Preserve the old source and decline the irreversible departure.
    pr::Gate wrong_stock(profiles,saves);route.transaction=10;wt=wrong_stock.prepare(route,clean_capture,source_witness);CHECK(wt);
    const auto wrong_graph=image("wrong actual loaded graph fixture");CHECK(wrong_graph&&publish(route,wrong_graph));
    CHECK(wrong_stock.seal_arrival(*wt,{route,pr::slot_name(route),wrong_graph},writer_witness));
    CHECK(wrong_stock.pin_input(*wt,pr::slot_name(route))==wrong_graph);
    CHECK(wrong_stock.load_input(*wt,pr::slot_name(route),wrong_graph->bytes.data(),wrong_graph->bytes.size()));
    auto bad_graph=pr::Loaded{to,world,campaign,arrival_key(wrong_graph),0,43,99};
    CHECK(!wrong_stock.stock_loaded(*wt,bad_graph,load_witness));bad_graph.graph=42;
    CHECK(!wrong_stock.stock_loaded(*wt,bad_graph,load_witness)&&!wrong_stock.capture_for_writer(*wt,at,scene_witness));
    pr::Gate abandoned(profiles,saves);route.transaction=11;wt=abandoned.prepare(route,clean_capture,source_witness);CHECK(wt);
    const auto abandoned_image=image("abandoned route exact arrival bytes");CHECK(abandoned_image&&publish(route,abandoned_image));
    CHECK(abandoned.seal_arrival(*wt,{route,pr::slot_name(route),abandoned_image},writer_witness));
    CHECK(abandoned.invalidate()); // unrelated actual load, restart, or unexpected teardown
    CHECK(!abandoned.load_input(*wt,pr::slot_name(route),abandoned_image->bytes.data(),abandoned_image->bytes.size()));
    CHECK(store.load_checkpoint(to,campaign,arrival_key(abandoned_image)).status==p::Status::restored); // preserve already valid immutable checkpoint
    pr::Gate race(profiles,saves);route.transaction=12;wt=race.prepare(route,clean_capture,source_witness);CHECK(wt);
    CHECK(store.update(*c,1,expected[2].state).status==p::Status::updated);
    const auto revision_race=image("stale third profile revision fixture");CHECK(revision_race&&publish(route,revision_race));
    CHECK(!race.seal_arrival(*wt,{route,pr::slot_name(route),revision_race},writer_witness));
    CHECK(store.load_checkpoint(to,campaign,arrival_key(revision_race)).status==p::Status::missing);
    const auto still=store.load_checkpoint(from,campaign,source_key);CHECK(still.status==p::Status::restored&&still.members.size()==3);
    std::cout<<"PRIVATE_ROUTE_CARRY_CONTRACT_OK exact 3 member freeze, exclusive destination save, loaded scope, one-shot writer, no old slot or Ready bypass\n";
}
