#include "host_save_baseline.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
using namespace oxrmp;
namespace fs=std::filesystem;
using namespace host_save_baseline;
using Bytes=std::vector<std::uint8_t>;
#define CHECK(x) do{if(!(x)){std::cerr<<"baseline failed line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
void le(Bytes& b,std::uint64_t n,unsigned count){while(count--){b.push_back(static_cast<std::uint8_t>(n));n>>=8;}}
void tlv(Bytes& b,std::uint32_t t,const Bytes& payload){le(b,t,4);le(b,payload.size(),4);b.insert(b.end(),payload.begin(),payload.end());}
Bytes stream(party_profile::Guid spawn={31,32}){
    Bytes b,s,v={'a','l','l',0},t,o;
    le(v,spawn[0],8);le(v,spawn[1],8);tlv(s,0,v);tlv(s,1,Bytes{0,0,0,0});
    tlv(b,0,Bytes{7,0,0,0});tlv(b,1,s);
    le(o,1,4);le(o,3,2);le(o,1,2);le(o,0,1);le(o,2,2);le(o,0,2);tlv(b,2,o);
    le(t,1234567,8);le(t,0x3f800000,4);le(t,0x3f800000,4);tlv(b,5,t);tlv(b,9,Bytes{0});
    tlv(b,0x46584f48,Bytes{9,8,7});return b; // optional OXRMP receipts not replayed
}
int main(){
    const auto dir=fs::temp_directory_path()/("oxrmp-host-baseline-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directory(dir);
    struct Cleanup{fs::path d;~Cleanup(){std::error_code e;fs::remove_all(d,e);}} cleanup{dir};
    fs::path solo=dir/"solo.scop";{std::ofstream f(solo);f<<"unchanged";}
    Context host{{{31,32},{41,42}},99,55};
    const auto raw=stream();auto source=inspect(raw.data(),raw.size());
    CHECK(source&&source->spawn==host.world.spawn&&source->game_time==1234567&&source->objects==1);
    // Actual optional history travels within the same stock payload. No
    // old actor IDs/paths are looked up, and the original source witness
    // may not publish a foreign campaign or graph history.
    namespace ga=managed_guest_attribution;
    const personal::Guid campaign{73,74};const auto lineage=dropin_lineage::encode(campaign);
    const ga::Target target{99,55,1,1,5,6,7,8,9,2,10};
    const ga::Snapshot history{{host.world,campaign},{{1,{81,82},target,.9f,.7f,true}}};
    auto with_history=raw;tlv(with_history,dropin_lineage::tag,Bytes(lineage.begin(),lineage.end()));
    const auto history_bytes=ga::encode(history);CHECK(!history_bytes.empty());tlv(with_history,ga::chunk_tag,history_bytes);
    auto source_history=inspect(with_history.data(),with_history.size());CHECK(source_history&&source_history->attribution_world&&*source_history->attribution_world==host.world);
    const std::uint8_t opaque_history[]={9,4,7};checkpoint_file::Header hd_history{UINT32_MAX,7,static_cast<std::uint32_t>(with_history.size())};
    auto history_image=party_disk::capture(hd_history.data(),opaque_history,sizeof(opaque_history));CHECK(history_image);
    Stage history_stage;auto foreign_graph=host;foreign_graph.world.graph[0]++;
    CHECK(!history_stage.remember(foreign_graph,1,*source_history,history_image)&&history_stage.remember(host,1,*source_history,history_image));
    auto foreign_history=history;foreign_history.context.campaign[0]++;
    auto foreign=raw;tlv(foreign,dropin_lineage::tag,Bytes(lineage.begin(),lineage.end()));tlv(foreign,ga::chunk_tag,ga::encode(foreign_history));
    CHECK(!inspect(foreign.data(),foreign.size()));
    foreign=with_history;foreign.back()^=1;CHECK(!inspect(foreign.data(),foreign.size()));
    auto bad=raw;bad.pop_back();CHECK(!inspect(bad.data(),bad.size()));bad=raw;bad[8]=8;CHECK(!inspect(bad.data(),bad.size()));
    bad=raw;bad[15]|=128;CHECK(!inspect(bad.data(),bad.size())); // compressed spawn root
    bad=raw;tlv(bad,5,Bytes(16,0));CHECK(!inspect(bad.data(),bad.size()));
    bad=stream({0,0});CHECK(!inspect(bad.data(),bad.size()));CHECK(!inspect(nullptr,0));
    // Pick stock object root by walking the known-good fixture, then independently corrupt packet header/length/count.
    std::size_t objects=0;
    for(std::size_t i=0;i+8<=raw.size();){if(raw[i]==2){objects=i+8;break;}i+=8+raw[i+4];}
    CHECK(objects>0);bad=raw;bad[objects]=255;CHECK(!inspect(bad.data(),bad.size()));
    bad=raw;bad[objects+4]=255;CHECK(!inspect(bad.data(),bad.size()));
    bad=raw;bad[objects+6]=0;CHECK(!inspect(bad.data(),bad.size()));
    bad=raw;bad[objects+11]=1;CHECK(!inspect(bad.data(),bad.size()));
    bad=raw;for(int i=0;i<64;++i)tlv(bad,0x5555,Bytes{});CHECK(!inspect(bad.data(),bad.size()));
    // Three opaque compressed bytes model the stock write callback; the standalone contract NEVER decompresses them.
    const std::uint8_t opaque[]={8,11,14};checkpoint_file::Header hd{UINT32_MAX,7,static_cast<std::uint32_t>(raw.size())};
    auto image=party_disk::capture(hd.data(),opaque,sizeof(opaque));CHECK(image);
    Stage s;auto wrong=host;wrong.world.spawn[0]++;
    CHECK(!s.remember(wrong,1,*source,image));CHECK(!s.remember(host,0,*source,image));
    auto mismatch=*source;++mismatch.source_size;CHECK(!s.remember(host,1,mismatch,image));
    CHECK(s.remember(host,1,*source,image));CHECK(!s.prepare(wrong,101,dir));
    wrong=host;++wrong.world.graph[1];CHECK(!s.prepare(wrong,101,dir));wrong=host;++wrong.epoch;CHECK(!s.prepare(wrong,101,dir));wrong=host;++wrong.level;CHECK(!s.prepare(wrong,101,dir));
    CHECK(!s.prepare(host,0,dir));auto first=s.prepare(host,101,dir);CHECK(first&&first->receipt==image->receipt&&first->generation==1&&first->byte_count==15);
    CHECK(s.prepare(host,101,dir));CHECK(!s.prepare(host,102,dir));auto slot=dir/"oxrmp_cp_15_101_1_1.scop";
    CHECK(fs::exists(slot));{std::fstream f(slot,std::ios::in|std::ios::out|std::ios::binary);f.seekp(-1,std::ios::end);f.put('x');}
    CHECK(!s.prepare(host,101,dir)); // never repair with a rewrite
    s.clear();CHECK(!s.prepare(host,101,dir));CHECK(s.remember(host,1,*source,image));
    CHECK(!s.prepare(host,101,dir)); // colliding existing immutable slot, even if a different process owns it
    s.clear();CHECK(s.remember(host,2,*source,image));CHECK(s.prepare(host,101,dir));s.clear();
    {std::ifstream f(solo);std::string value;f>>value;CHECK(value=="unchanged");}
    std::cout<<"host-only baseline: native serialized facts, exact immutable staging, no foreign load\n";
}
