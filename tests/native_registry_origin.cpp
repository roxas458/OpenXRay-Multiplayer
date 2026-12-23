// Source-linked against exactly the patched pinned stock registry. No game
// assets or fabricated live AI object. The two candidate rows are fixtures;
// registry erase/destruction, save/load, writer and reader below are real.
#include "alife_object_registry.cpp"
#include <cstdio>
using namespace oxrmp;
namespace o=oxrmp::origin;
namespace d=oxrmp::origin::detail;
#define CHECK(v) do{if(!(v)){std::fprintf(stderr,"stock origin lifecycle line %d\n",__LINE__);return 1;}}while(false)
int main(){
#ifdef _WIN32
    _putenv_s("OXRMP_LOCAL_DROPIN","1");
#else
    setenv("OXRMP_LOCAL_DROPIN","1",1);
#endif
    const party_profile::World world{{11,12},{13,14}};
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"t"),wire_version};
    const registry_origin::Scope scope{world,{81,82},{23,campaign_level_id(profile.adapter),73,1024,5}};
    auto seed=[&](CALifeObjectRegistry& reg){
        const auto& base=scope.base; o::WriterPass w(true);d::start(&reg,d::Phase::writer);
        for(std::uint32_t i=1;i<=2;++i){
            const auto id=static_cast<std::uint16_t>(i==1?24:42);
            d::append(&reg,id,i,d::Phase::writer,[&]{return registry_origin::Row{i,id,9,AgentKind::mutant,101,"dog_weak"};});
        }
        d::finish(&reg,2,d::Phase::writer);
        return o::writer_verified(world,base.epoch,base.level,base.generation,base.receipt,base.byte_count,2)&&
               o::capture_verified(profile,world,scope.campaign,base);
    };
    auto bind=[&](std::uint16_t id){return d::scene(scope,id,AgentKind::mutant,101,"dog_weak");};
    {
        CALifeObjectRegistry reg(nullptr);CHECK(seed(reg));CHECK(bind(24)&&bind(42));
        // remove() erases the key only; there is deliberately NO fake live CSE.
        reg.objects().emplace(24,nullptr);reg.remove(24);CHECK(!bind(24)&&bind(42));
        reg.objects().emplace(24,nullptr);CHECK(!bind(24));reg.remove(24);
        CMemoryWriter stream;reg.save(stream);IReader reader(stream.pointer(),static_cast<int>(stream.size()));
        CHECK(reader.find_chunk(OBJECT_CHUNK_DATA)==sizeof(u32)&&reader.r_u32()==0);
        reader.seek(0);reg.load(reader);CHECK(!bind(42)&&!o::current_scope());
        CHECK(seed(reg)&&bind(42));
    }
    CHECK(!bind(42)&&!o::current_scope());
    std::puts("pinned CALifeObjectRegistry: stock map erase + ID reuse, empty native save/load + destruction withdraw verified rows");
}
