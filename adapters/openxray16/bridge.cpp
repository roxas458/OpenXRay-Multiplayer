#include "bridge.hpp"
#include "oxrmp/endpoint.hpp"
#include "oxrmp/replica.hpp"
#include <cstdlib>
#include <cstring>
#include <memory>
#include <chrono>
#include <cmath>
#include <cstdio>
namespace oxrmp::native {
namespace {
using Clock=std::chrono::steady_clock;
std::unique_ptr<Endpoint> endpoint;
Replicas replicas;
std::string map;
bool attempted=false;
std::uint32_t sequence=0;
Pose last{};
Clock::time_point last_send{}, last_log{};
double time_now() { return std::chrono::duration<double>(Clock::now().time_since_epoch()).count(); }
}
void tick(Logger log,const char* level,const float* position,const float* look) noexcept {
    try {
        if(!level || !*level || !position || !look) { if(endpoint) stop(); return; }
        if(map!=level) { stop(); map=level; }
        if(!attempted) {
            attempted=true;
            const char* mode=std::getenv("OXRMP_MODE");
            const char* manifest=std::getenv("OXRMP_MANIFEST");
            const char* game=std::getenv("OXRMP_GAME");
            if(!mode || !manifest || !game) return;
            Game target;
            if(std::strcmp(game,"cop")==0) target=Game::call_of_pripyat;
            else if(std::strcmp(game,"cs")==0) target=Game::clear_sky;
            else return;
            Profile p{target,"openxray16:"+map,manifest,3};
            endpoint=std::make_unique<Endpoint>();
            const char* address=std::getenv("OXRMP_ADDRESS");
            if(!address) address="127.0.0.1";
            bool ok=false;
            if(std::strcmp(mode,"host")==0) { ok=endpoint->listen(29860,p,address); if(ok) endpoint->ready(); }
            else if(std::strcmp(mode,"client")==0) ok=endpoint->connect(29860,p,address);
            if(!ok) { endpoint.reset(); log("OXRMP: transport initialization failed"); return; }
            char message[256];
            std::snprintf(message,sizeof message,"OXRMP: 0.4.2-dev mode=%s level=%s protocol=3",mode,map.c_str());
            log(message);
            log("OXRMP: level-scoped local transport started");
        }
        if(!endpoint) return;
        auto now=Clock::now(); double t=time_now();
        for(const auto& m:endpoint->poll()) {
            if(m.kind==Kind::welcome) { log("OXRMP: session admitted"); endpoint->ready(); }
            else if(m.kind==Kind::reject) log("OXRMP: session rejected");
            else if(m.id!=endpoint->id()) {
                if(m.kind==Kind::joined) log("OXRMP: participant joined");
                if(m.kind==Kind::left) log("OXRMP: participant left");
                if(m.kind==Kind::ready) log("OXRMP: participant ready");
                replicas.apply(m,t);
                if(m.kind==Kind::pose && now-last_log>std::chrono::seconds(1)) {
                    auto s=replicas.sample(m.id,t);
                    if(s) { char buf[192]; std::snprintf(buf,sizeof buf,"OXRMP remote %llu: %.2f %.2f %.2f",static_cast<unsigned long long>(m.id),s->position[0],s->position[1],s->position[2]); log(buf); last_log=now; }
                }
            }
        }
        if(!endpoint->active()) { log("OXRMP: session closed"); endpoint.reset(); replicas.clear(); return; }
        if(now-last_send<std::chrono::milliseconds(75) || sequence==0xffffffffu) return;
        Pose pose; pose.sequence=sequence+1;
        double norm=0;
        for(unsigned i=0;i<3;++i) {
            if(!std::isfinite(position[i]) || std::abs(position[i])>1000000.f || !std::isfinite(look[i])) return;
            norm+=double(look[i])*look[i];
            pose.position[i]=static_cast<std::int32_t>(std::lround(double(position[i])*100));
        }
        if(norm<0.0001 || !std::isfinite(norm)) return;
        for(unsigned i=0;i<3;++i) pose.look[i]=static_cast<std::int32_t>(std::lround(look[i]/std::sqrt(norm)*1000));
        double travel2=0;
        for(unsigned i=0;i<3;++i) { const auto delta=double(pose.position[i])-last.position[i]; travel2+=delta*delta; }
        pose.moving=sequence && travel2>=(last.moving?4.0:16.0);
        if(endpoint->publish(pose)) { last=pose; sequence=pose.sequence; last_send=now; }
    } catch(...) { endpoint.reset(); replicas.clear(); log("OXRMP: bridge stopped after error"); }
}
std::vector<RemoteView> visible() {
    std::vector<RemoteView> result;
    for(const auto& entry:replicas.visible(time_now()))
        result.push_back({entry.first,entry.second.position,entry.second.look,entry.second.moving});
    return result;
}
void stop() noexcept { endpoint.reset(); replicas.clear(); attempted=false; map.clear(); sequence=0; last={}; last_send={}; last_log={}; }
}
