#include "oxrmp/checkpoint_state.hpp"
#include "checkpoint_file.hpp"
#include <iostream>
#include <chrono>
#include <thread>
namespace fs=std::filesystem;
using namespace oxrmp;
int main() {
 SyncFrame f{123,1,77,0,0,SyncVerb::save};checkpoint::Host h;checkpoint::Guest g;
 if(!h.begin(f,{2,3})||h.begin(f,{2,3}))return 1;
 using A=checkpoint::Guest::Action;
 if(g.receive(f)!=A::save||!g.acknowledge(SyncVerb::saved)||g.receive(f)!=A::ignore)return 2;
 if(h.receive(4,g.last)||!h.receive(2,g.last)||h.receive(2,g.last)||h.commit())return 3;
 auto wrong=g.last;wrong.nonce++;if(h.receive(3,wrong))return 4;
 SyncFrame dest{123,2,77,88,5,SyncVerb::prepare};h={};if(!h.begin(dest,{2,3})||g.receive(dest)!=A::prepare)return 5;
 auto premature=dest;premature.verb=SyncVerb::commit;if(g.receive(premature)!=A::ignore)return 6;
 if(!g.acknowledge(SyncVerb::ready)||!h.receive(2,g.last)||h.commit()||!h.receive(3,g.last)||!h.commit())return 7;
 if(g.receive(h.frame)!=A::commit||g.receive(h.frame)!=A::ignore||!g.acknowledge(SyncVerb::departing)||!h.receive(3,g.last))return 8;
 if(g.receive(f)!=A::ignore)return 9;
 // The host decision precedes guest departure. A lost final receipt cannot roll back either staged save.
 auto receipt=h.frame;receipt.verb=SyncVerb::recorded;
 auto bogus=receipt;bogus.tx++;if(g.receive(bogus)!=A::ignore)return 20;
 auto reject=h.frame;reject.verb=SyncVerb::cancel;
 if(g.receive(reject)!=A::ignore||g.receive(receipt)!=A::release||g.receive(receipt)!=A::ignore)return 21;
 using D=checkpoint::Departure;const auto t=D::Clock::now();
 D d;d.stage(false,h.frame,t);
 if(d.take(false,false,t)||!d.hold()||d.take(true,false,t)||d.confirm(bogus)||!d.confirm(receipt)||
    !d.take(true,false,t)||d.take(true,false,t))return 22;
 d.stage(false,h.frame,t);d.hold();
 if(d.take(true,false,t+std::chrono::seconds(7))||!d.take(true,false,t+std::chrono::seconds(8))||d.receipt)return 23;
 d.stage(true,h.frame,t);d.hold();
 if(d.take(true,true,t+std::chrono::seconds(14))||!d.take(true,true,t+std::chrono::seconds(15))||d.receipt)return 24;
 d.stage(true,h.frame,t);d.hold();if(!d.take(true,false,t)||d.take(true,false,t))return 25;
 d.stage(false,h.frame,t);d.hold();if(!d.take(false,false,t))return 26;
 std::vector<std::uint8_t> ack;if(!sync_encode(ack,true,1,receipt)||sync_encode(ack,false,2,receipt))return 27;
 std::vector<std::uint8_t>b;if(!sync_encode(b,true,1,dest)||b.size()!=37)return 10;
 SyncFrame r{};if(!sync_decode(b.data(),b.size(),true,1,r)||!sync_same(r,dest)||sync_decode(b.data(),36,true,1,r)||sync_decode(b.data(),37,false,2,r))return 11;
 auto path=fs::temp_directory_path()/("oxrmp-cptest-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 fs::create_directory(path);
 struct Clean{fs::path d;~Clean(){std::error_code e;fs::remove_all(d,e);}} clean{path};
 const char data[]="compressed-payload",other[]="not the same save!";
 checkpoint_file::Header hd{0xffffffffu,410,80};
 if(checkpoint_file::publish(path,"../profile",hd,data,sizeof(data)))return 12;
 const char* slot="oxrmp_cp_12_21_2";
 // Two processes may share a local save directory. A simultaneous publish must pick one immutable file.
 bool a=false,c=false;
 std::thread writer([&]{a=checkpoint_file::publish(path,slot,hd,data,sizeof(data));});
 c=checkpoint_file::publish(path,slot,hd,other,sizeof(other));writer.join();
 if(a==c)return 13;
 auto file=path/(std::string(slot)+".scop");
 if(!checkpoint_file::verify(file,hd,a?data:other,a?sizeof(data):sizeof(other)))return 14;
 if(checkpoint_file::publish(path,slot,hd,data,sizeof(data)))return 15;
 std::ofstream corrupt(file,std::ios::binary|std::ios::app);corrupt<<'!';corrupt.close();
 if(checkpoint_file::verify(file,hd,data,sizeof(data))||checkpoint_file::verify(file,hd,other,sizeof(other)))return 16;
 std::cout<<"CHECKPOINT_STATE_FILE_OK\n";
}
