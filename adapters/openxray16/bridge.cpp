#include "bridge.hpp"
#include "oxrmp/endpoint.hpp"
#include <cstdlib>
#include <cstring>
#include <memory>
namespace oxrmp::native {
namespace {
std::unique_ptr<Endpoint> endpoint;
bool attempted=false;
}
void tick(Logger log) noexcept {
    try {
        if(!attempted) {
            attempted=true;
            const char* mode=std::getenv("OXRMP_MODE");
            const char* manifest=std::getenv("OXRMP_MANIFEST");
            const char* game=std::getenv("OXRMP_GAME");
            if(!mode || !manifest || !game) return;
            Game target;
            if(std::strcmp(game,"cop")==0) target=Game::call_of_pripyat;
            else if(std::strcmp(game,"cs")==0) target=Game::clear_sky;
            else { log("OXRMP: unsupported experimental game profile"); return; }
            Profile p{target,"openxray16",manifest,1};
            endpoint=std::make_unique<Endpoint>();
            bool ok=false;
            if(std::strcmp(mode,"host")==0) ok=endpoint->listen(29860,p);
            else if(std::strcmp(mode,"client")==0) ok=endpoint->connect(29860,p);
            if(!ok) { endpoint.reset(); log("OXRMP: transport initialization failed"); return; }
            log("OXRMP: loopback transport started");
        }
        if(!endpoint) return;
        for(const auto& m:endpoint->poll()) {
            switch(m.kind) {
            case Kind::welcome: log("OXRMP: session admitted"); endpoint->ready(); break;
            case Kind::joined: log("OXRMP: participant joined"); break;
            case Kind::left: log("OXRMP: participant left"); break;
            case Kind::ready: log("OXRMP: participant level callback ready"); break;
            case Kind::reject: log("OXRMP: session rejected"); break;
            default: break;
            }
        }
        if(!endpoint->active()) { log("OXRMP: session closed"); endpoint.reset(); }
    } catch(...) { endpoint.reset(); log("OXRMP: bridge stopped after error"); }
}
void stop() noexcept { endpoint.reset(); attempted=false; }
}
