#include "oxrmp/dropin_bootstrap.hpp"
#include "oxrmp/personal_profile_store.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <thread>
using namespace oxrmp;
namespace pp=oxrmp::personal;namespace fs=std::filesystem;
#define CHECK(x) do{if(!(x)){std::cerr<<"party checkpoint failed at "<<__LINE__<<": "<<#x<<'\n';return 1;}}while(false)
static int race(const fs::path& root,unsigned id){
 const party_profile::World world{{7,8},{9,10}};
 const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"squad"),wire_version};
 const pp::Guid campaign{1,2};auto fox=pp::bind_guest(profile,campaign,{3,4}),raven=pp::bind_guest(profile,campaign,{5,6});
 pp::Store store(root);const pp::CheckpointKey key{campaign_level_id(profile.adapter),111,500};
 if(id==0)return store.join(*fox,pp::Arrival::first).status==pp::Status::created&&store.join(*raven,pp::Arrival::first).status==pp::Status::created?0:3;
 if(id==9){auto restored=store.load_checkpoint(profile,campaign,key);if(restored.status!=pp::Status::restored||restored.members.size()!=2)return 3;std::cout<<restored.members[0].state.health<<'\n';return 0;}
 if(id>8)return 3;
 auto left=pp::starter(),right=pp::starter();left.health=static_cast<std::uint16_t>(id);left.items.erase(left.items.begin()+2);right.items[2].count=2;
 std::cout<<"ready\n"<<std::flush;std::string start;if(!std::getline(std::cin,start))return 3;
 for(unsigned n=0;n<1000;++n){const auto r=store.seal_checkpoint(profile,campaign,key,{{*fox,1,left},{*raven,1,right}});
  if(r.status==pp::Status::created){std::cout<<"created\n";return 0;}
  if(r.status==pp::Status::conflict){std::cout<<"conflict\n";return 0;}
  if(r.status!=pp::Status::unavailable)return 3;
  std::this_thread::sleep_for(std::chrono::milliseconds(2));
 }
 return 3;
}
int main(int argc,char** argv){
 if(argc==3)return race(fs::path(argv[1]),static_cast<unsigned>(std::stoul(argv[2])));
 const auto root=fs::temp_directory_path()/("oxrmp_cp_personal_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 CHECK(fs::create_directory(root));struct Cleanup{fs::path d;~Cleanup(){std::error_code e;fs::remove_all(d,e);}}cleanup{root};
 const party_profile::World world{{7,8},{9,10}};
 const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"squad"),wire_version};
 const pp::Guid campaign{1,2};auto fox=pp::bind_guest(profile,campaign,{3,4}),raven=pp::bind_guest(profile,campaign,{5,6});CHECK(fox&&raven);
 pp::Store store(root);CHECK(store.join(*fox,pp::Arrival::first).status==pp::Status::created);CHECK(store.join(*raven,pp::Arrival::first).status==pp::Status::created);
 pp::CheckpointKey a{campaign_level_id(profile.adapter),111,500},b{campaign_level_id(profile.adapter),222,600};
 CHECK(store.load_checkpoint(profile,campaign,a).status==pp::Status::missing);
 auto left=pp::starter(),right=pp::starter();left.items.erase(left.items.begin()+2);right.items[2].count=2;CHECK(pp::valid(left)&&pp::valid(right));
 std::vector<pp::CheckpointMember> members{{*raven,1,right},{*fox,1,left}};
 CHECK(store.seal_checkpoint(profile,campaign,a,members).status==pp::Status::created);
 auto saved=store.load_checkpoint(profile,campaign,a);CHECK(saved.status==pp::Status::restored&&saved.members.size()==2);
 CHECK(saved.members[0].key.player()==fox->player()&&saved.members[0].state==left&&saved.members[0].expected_revision==1);
 CHECK(saved.members[1].key.player()==raven->player()&&saved.members[1].state==right);
 CHECK(store.join(*fox,pp::Arrival::returning).record->state==pp::starter());CHECK(store.join(*raven,pp::Arrival::returning).record->state==pp::starter());
 CHECK(store.seal_checkpoint(profile,campaign,a,members).status==pp::Status::restored);
 auto different=members;different[0].state.health=50;CHECK(store.seal_checkpoint(profile,campaign,a,different).status==pp::Status::conflict);
 auto repeated=members;repeated.push_back(members[0]);CHECK(store.seal_checkpoint(profile,campaign,b,repeated).status==pp::Status::invalid);
 auto stale=members;stale[0].expected_revision=2;CHECK(store.seal_checkpoint(profile,campaign,b,stale).status==pp::Status::conflict);
 CHECK(store.load_checkpoint(profile,campaign,b).status==pp::Status::missing);
 CHECK(store.seal_checkpoint(profile,campaign,b,different).status==pp::Status::created);
 CHECK(store.load_checkpoint(profile,campaign,a).members[1].state==right);
 auto bad=profile;bad.manifest=party_profile::manifest(world,"other");CHECK(store.load_checkpoint(bad,campaign,a).status==pp::Status::unreadable);
 CHECK(store.load_checkpoint(profile,{99,7},a).status==pp::Status::missing);
 const auto file=store.checkpoint_file(profile,campaign,a);CHECK(!file.empty()&&fs::is_regular_file(file));
#ifndef _WIN32
 // Simulate process death after the atomic no-clobber link but before removal
 // of the staging name. A locked reader repairs only this exact interrupted pair.
 const auto pending=file.parent_path()/"checkpoint.pending";fs::create_hard_link(file,pending);
 CHECK(store.load_checkpoint(profile,campaign,a).status==pp::Status::restored&&!fs::exists(pending));
#endif
 // A hard or symbolic alias cannot be used to replace a checkpoint. Damaged
 // snapshots never create starter kits or read individual profiles as a fallback.
 {std::fstream out(file,std::ios::binary|std::ios::in|std::ios::out);out.seekp(7);out.put(static_cast<char>(0xff));}
 CHECK(store.load_checkpoint(profile,campaign,a).status==pp::Status::unreadable);
 CHECK(store.seal_checkpoint(profile,campaign,a,members).status==pp::Status::unreadable);
 CHECK(store.load_checkpoint(profile,campaign,b).status==pp::Status::restored);
#ifndef _WIN32
 fs::remove(file);fs::create_symlink(store.file_for(*fox),file);CHECK(store.load_checkpoint(profile,campaign,a).status==pp::Status::unreadable);
 CHECK(store.seal_checkpoint(profile,campaign,a,members).status==pp::Status::unreadable&&fs::is_symlink(file));
#endif
 // Dormant loaded-group recovery: the complete actual independent files
 // and stable approved subset must match under the same store lock. A new
 // common key copies only the immutable group, not any personal profile.
 const auto closed=store.load_checkpoint(profile,campaign,b);CHECK(closed.status==pp::Status::restored&&closed.members.size()==2);
 const pp::Guid new_invite{11,12};const std::vector<pp::Guid> approved{fox->player(),raven->player(),new_invite};
 const pp::CheckpointKey c{b.level,333,700},d{b.level,444,800};
 CHECK(store.load_closed_checkpoint(profile,campaign,b,approved).status==pp::Status::restored);
 CHECK(store.load_closed_checkpoint(profile,campaign,b,{fox->player()}).status==pp::Status::conflict);
 const auto before_fox=store.join(*fox,pp::Arrival::returning),before_raven=store.join(*raven,pp::Arrival::returning);
 auto altered=closed.members;altered.front().state.health=20;
 CHECK(store.copy_closed_checkpoint(profile,campaign,b,c,approved,altered).status==pp::Status::conflict);
 CHECK(store.load_checkpoint(profile,campaign,c).status==pp::Status::missing);
 const auto copied=store.copy_closed_checkpoint(profile,campaign,b,c,approved,closed.members);
 CHECK(copied.status==pp::Status::created&&copied.members.size()==closed.members.size());
 for(std::size_t n=0;n<copied.members.size();++n)CHECK(copied.members[n].key.player()==closed.members[n].key.player()&&copied.members[n].state==closed.members[n].state&&copied.members[n].expected_revision==closed.members[n].expected_revision);
 CHECK(store.copy_closed_checkpoint(profile,campaign,b,c,approved,closed.members).status==pp::Status::restored);
 CHECK(store.copy_closed_checkpoint(profile,campaign,b,c,approved,altered).status==pp::Status::conflict);
 // Cross-level arrival copies the identical stable binding records only
 // under the new coherent target profile and independently verified key.
 auto target=profile;target.adapter="openxray16:jupiter";
 const pp::CheckpointKey arrival{oxrmp::campaign_level_id(target.adapter),555,900};
 auto foreign=target;foreign.manifest+="x";
 CHECK(store.copy_closed_checkpoint(profile,foreign,campaign,b,arrival,approved,closed.members).status==pp::Status::invalid);
 CHECK(store.copy_closed_checkpoint(profile,profile,campaign,b,arrival,approved,closed.members).status==pp::Status::invalid);
 CHECK(store.copy_closed_checkpoint(profile,target,campaign,b,arrival,approved,altered).status==pp::Status::conflict);
 const auto carried=store.copy_closed_checkpoint(profile,target,campaign,b,arrival,approved,closed.members);
 CHECK(carried.status==pp::Status::created&&carried.members.size()==closed.members.size());
 CHECK(store.load_closed_checkpoint(target,campaign,arrival,approved).status==pp::Status::restored);
 CHECK(store.copy_closed_checkpoint(profile,target,campaign,b,arrival,approved,closed.members).status==pp::Status::restored);
 for(std::size_t n=0;n<carried.members.size();++n)CHECK(carried.members[n].key.player()==closed.members[n].key.player()&&carried.members[n].state==closed.members[n].state&&carried.members[n].expected_revision==closed.members[n].expected_revision);
 auto after_fox=store.join(*fox,pp::Arrival::returning),after_raven=store.join(*raven,pp::Arrival::returning);
 CHECK(after_fox.record->revision==before_fox.record->revision&&after_fox.record->state==before_fox.record->state);
 CHECK(after_raven.record->revision==before_raven.record->revision&&after_raven.record->state==before_raven.record->state);
 // Active captured member advances only a new immutable group. The absent
 // member's exact record and both independent original profiles are unchanged.
 const pp::CheckpointKey active{b.level,666,1000};
 auto audited=closed.members;audited[0].state.health=20;
 CHECK(store.seal_closed_checkpoint(profile,campaign,b,active,approved,altered,audited).status==pp::Status::conflict);
 auto omitted=audited;omitted.pop_back();CHECK(store.seal_closed_checkpoint(profile,campaign,b,active,approved,closed.members,omitted).status==pp::Status::invalid);
 auto wrong_revision=audited;wrong_revision[0].expected_revision++;
 CHECK(store.seal_closed_checkpoint(profile,campaign,b,active,approved,closed.members,wrong_revision).status==pp::Status::conflict);
 CHECK(store.seal_closed_checkpoint(profile,campaign,b,b,approved,closed.members,audited).status==pp::Status::conflict);
 CHECK(store.seal_closed_checkpoint(profile,campaign,b,b,approved,closed.members,closed.members).status==pp::Status::restored);
 CHECK(store.seal_closed_checkpoint(profile,campaign,b,active,approved,closed.members,audited).status==pp::Status::created);
 CHECK(store.seal_closed_checkpoint(profile,campaign,b,active,approved,closed.members,audited).status==pp::Status::restored);
 CHECK(store.seal_closed_checkpoint(profile,campaign,b,active,approved,closed.members,closed.members).status==pp::Status::conflict);
 // A real active source and retired private audit carry the changed member
 // into another level only at a separately verified destination key.
 const pp::CheckpointKey active_arrival{arrival.level,777,1100};
 CHECK(store.seal_closed_checkpoint(profile,foreign,campaign,b,active_arrival,approved,closed.members,audited).status==pp::Status::invalid);
 CHECK(store.seal_closed_checkpoint(profile,profile,campaign,b,active_arrival,approved,closed.members,audited).status==pp::Status::invalid);
 CHECK(store.seal_closed_checkpoint(profile,target,campaign,b,active_arrival,approved,altered,audited).status==pp::Status::conflict);
 CHECK(store.seal_closed_checkpoint(profile,target,campaign,b,active_arrival,approved,closed.members,audited).status==pp::Status::created);
 CHECK(store.seal_closed_checkpoint(profile,target,campaign,b,active_arrival,approved,closed.members,audited).status==pp::Status::restored);
 CHECK(store.seal_closed_checkpoint(profile,target,campaign,b,active_arrival,approved,closed.members,closed.members).status==pp::Status::conflict);
 const auto active_carried=store.load_closed_checkpoint(target,campaign,active_arrival,approved);
 CHECK(active_carried.status==pp::Status::restored&&active_carried.members[0].state==audited[0].state&&active_carried.members[1].state==closed.members[1].state);
 CHECK(store.load_closed_checkpoint(profile,campaign,b,approved).members[0].state==closed.members[0].state);

 const auto current=store.load_closed_checkpoint(profile,campaign,active,approved);
 CHECK(current.status==pp::Status::restored&&current.members[0].state==audited[0].state&&current.members[1].state==closed.members[1].state);
 CHECK(store.load_closed_checkpoint(profile,campaign,b,approved).members[0].state==closed.members[0].state);
 CHECK(store.join(*fox,pp::Arrival::returning).record->state==before_fox.record->state);
 const auto orphan=store.file_for(*fox).parent_path()/"profile.pending";
 // Simulate process loss before the fixed stage became a committed .oprf.
 {std::ofstream pending_file(orphan);pending_file<<"incomplete local fixture";}
 const auto interrupted_size=fs::file_size(orphan);
 const auto reopened=store.load_closed_checkpoint(profile,campaign,b,approved);
 CHECK(reopened.status==pp::Status::restored&&reopened.members.size()==closed.members.size());
 CHECK(reopened.members[0].state==closed.members[0].state&&reopened.members[1].state==closed.members[1].state);
 const pp::CheckpointKey after_restart{b.level,8888,b.byte_count};
 CHECK(store.copy_closed_checkpoint(profile,campaign,b,after_restart,approved,closed.members).status==pp::Status::created);
 CHECK(fs::file_size(orphan)==interrupted_size); // the read/copy never modifies an uncommitted stage
 {std::ifstream f(orphan,std::ios::binary);std::string content(static_cast<std::size_t>(interrupted_size),'\0');
  CHECK(f.read(content.data(),static_cast<std::streamsize>(content.size()))&&content=="incomplete local fixture");}
 CHECK(fs::remove(orphan));
 // Unknown staging basenames and malformed filesystem entries stay fenced.
 const auto foreign_stage=orphan.parent_path()/"other.pending";
 {std::ofstream f(foreign_stage);f<<"other";}
 CHECK(store.load_closed_checkpoint(profile,campaign,b,approved).status==pp::Status::conflict);CHECK(fs::remove(foreign_stage));
 {std::ofstream f(orphan,std::ios::binary);f.seekp(pp::max_bytes);f.put('x');}
 CHECK(store.load_closed_checkpoint(profile,campaign,b,approved).status==pp::Status::conflict);CHECK(fs::remove(orphan));
 CHECK(fs::create_directory(orphan));
 CHECK(store.load_closed_checkpoint(profile,campaign,b,approved).status==pp::Status::conflict);CHECK(fs::remove(orphan));
 std::error_code link_error;fs::create_hard_link(store.file_for(*fox),orphan,link_error);
 if(!link_error){CHECK(store.load_closed_checkpoint(profile,campaign,b,approved).status==pp::Status::conflict);CHECK(fs::remove(orphan));}
 link_error.clear();fs::create_symlink(store.file_for(*fox),orphan,link_error);
 if(!link_error){CHECK(store.load_closed_checkpoint(profile,campaign,b,approved).status==pp::Status::conflict);CHECK(fs::remove(orphan));}
 auto extra=pp::bind_guest(profile,campaign,new_invite);CHECK(extra&&store.join(*extra,pp::Arrival::first).status==pp::Status::created);
 CHECK(store.load_closed_checkpoint(profile,campaign,b,approved).status==pp::Status::conflict);
 CHECK(store.copy_closed_checkpoint(profile,campaign,b,d,approved,closed.members).status==pp::Status::conflict);
 CHECK(store.load_checkpoint(profile,campaign,d).status==pp::Status::missing);
 CHECK(store.load_checkpoint(profile,campaign,c).status==pp::Status::restored);
 // Genuine supplemental first enrollment has one distinct new stock key.
 // Existing old snapshots and individual profiles never get overwritten.
 const auto late_root=root/"late";CHECK(fs::create_directory(late_root));pp::Store late(late_root);
 CHECK(late.join(*fox,pp::Arrival::first).status==pp::Status::created);
 const pp::CheckpointKey late_old{b.level,888,1200},late_new{b.level,999,1300};
 const std::vector<pp::CheckpointMember> earlier{{*fox,1,pp::starter()}};
 const std::vector<pp::Guid> late_approved{fox->player(),raven->player()};
 CHECK(late.seal_checkpoint(profile,campaign,late_old,earlier).status==pp::Status::created);
 auto live=earlier;live[0].state.health=50;
 const pp::CheckpointMember genuine{*raven,1,pp::managed_armed_starter()};
 auto fake=genuine;fake.state.health=1;
 CHECK(late.seal_closed_checkpoint_enroll(profile,campaign,late_old,late_new,late_approved,earlier,live,fake).status==pp::Status::invalid);
 CHECK(!fs::exists(late.file_for(*raven)));
 CHECK(late.seal_closed_checkpoint_enroll(profile,campaign,late_old,late_old,late_approved,earlier,live,genuine).status==pp::Status::invalid);
 const auto added=late.seal_closed_checkpoint_enroll(profile,campaign,late_old,late_new,late_approved,earlier,live,genuine);
 CHECK(added.status==pp::Status::created&&added.members.size()==2&&added.members[0].state==live[0].state&&added.members[1].state==genuine.state);
 CHECK(late.seal_closed_checkpoint_enroll(profile,campaign,late_old,late_new,late_approved,earlier,live,genuine).status==pp::Status::restored);
 CHECK(late.load_checkpoint(profile,campaign,late_old).members[0].state==earlier[0].state);
 CHECK(late.join(*fox,pp::Arrival::returning).record->state==earlier[0].state);
 CHECK(late.join(*raven,pp::Arrival::returning).record->state==genuine.state);
 CHECK(late.load_closed_checkpoint(profile,campaign,late_new,late_approved).status==pp::Status::restored);
 CHECK(late.load_closed_checkpoint(profile,campaign,late_old,late_approved).status==pp::Status::conflict);
 std::cout<<"atomic personal checkpoint set with exact lineage/receipt and no fallback OK\n";
}
