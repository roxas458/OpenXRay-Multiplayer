#include "personal_checkpoint_native.hpp"
#include "oxrmp/campaign.hpp"
#include <chrono>
#include <filesystem>
#include <iostream>
using namespace oxrmp;
namespace p=personal;namespace pc=personal_checkpoint_native;namespace fs=std::filesystem;
#define CHECK(x) do{if(!(x)){std::cerr<<"checkpoint gate line "<<__LINE__<<": "<<#x<<'\n';return 1;}}while(false)
namespace {
pc::Capture next;unsigned begins=0,ends=0;bool frozen=false,success=false;
pc::Capture capture(){++begins;frozen=true;return next;}
void finish(bool ok){++ends;success=ok;frozen=false;}
}
int main(){
 auto path=fs::temp_directory_path()/("oxrmp-cp-gate-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 CHECK(fs::create_directory(path));struct Clean{fs::path d;~Clean(){std::error_code e;fs::remove_all(d,e);}}clean{path};
 const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"gate"),wire_version};
 p::Guid campaign{5,6};auto a=p::bind_guest(profile,campaign,{7,8}),b=p::bind_guest(profile,campaign,{9,10});CHECK(a&&b);
 p::Store store(path);CHECK(store.join(*a,p::Arrival::first).status==p::Status::created&&store.join(*b,p::Arrival::first).status==p::Status::created);
 p::CheckpointKey key{campaign_level_id(profile.adapter),111,500},other{campaign_level_id(profile.adapter),222,500};
 auto left=p::starter(),right=p::starter();left.items.erase(left.items.begin()+2);right.items[2].count=2;
 pc::Gate gate;CHECK(gate.seal(path,profile,campaign,key,false)); // no private provider: legacy stock not blocked
 CHECK(gate.install(capture,finish)&&!gate.install(capture,finish));
 next={pc::CaptureState::blocked,profile,campaign,{}};gate.begin();CHECK(frozen&&!gate.seal(path,profile,campaign,key,true));gate.finish(false);CHECK(!frozen&&!success&&begins==1&&ends==1);
 next={pc::CaptureState::captured,profile,campaign,{{*a,1,left},{*b,1,right}}};gate.begin();CHECK(frozen);
 // The actual native save must be witnessed after the write; no guessed receipt
 // or prior epoch may authorize a group commit. A failed stage stays fail-closed.
 CHECK(!gate.seal(path,profile,campaign,key,false));CHECK(store.load_checkpoint(profile,campaign,key).status==p::Status::missing);
 gate.finish(false);CHECK(!frozen&&!success);
 gate.begin();CHECK(!gate.seal(path,profile,{88,99},key,true));gate.finish(false);
 gate.begin();next.members[0].state=right; // the captured immutable set precedes native link revocation
 CHECK(gate.seal(path,profile,campaign,key,true));CHECK(!gate.seal(path,profile,campaign,other,true));
 auto saved=store.load_checkpoint(profile,campaign,key);CHECK(saved.status==p::Status::restored&&saved.members[0].state==left&&saved.members[1].state==right);
 gate.finish(true);CHECK(success&&!frozen&&ends==4);CHECK(!gate.seal(path,profile,campaign,other,true)); // a new save must capture again
 gate.begin();gate.begin();CHECK(ends==5&&!success&&frozen);gate.finish(false);CHECK(ends==6&&!frozen);
 std::cout<<"PRE_NATIVE_SAVE_CAPTURE_EXACT_GROUP_PUBLISH_FENCE_OK\n";
}
