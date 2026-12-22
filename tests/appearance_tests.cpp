#include "oxrmp/appearance.hpp"
using namespace oxrmp;
int main() {
    AppearanceCatalog c;
    if(!c.add("Actors/Example.OGF") || model_id("Actors/Example.OGF")!=model_id("actors\\example")) return 1;
    if(c.resolve(model_id("actors\\example"))!="actors\\example") return 2;
    if(!c.resolve(42).empty() || c.add("../model") || c.add("C:/bad") || c.add("/bad") || c.add("a//b")) return 3;
    c.clear(); if(!c.resolve(model_id("actors\\example")).empty()) return 4;
    for(unsigned i=0;i<64;++i) if(!c.add("actor_"+std::to_string(i))) return 5;
    if(c.add("overflow")) return 6;
    // A remote hash that is unknown locally must not leave the peer meshless.
    c.clear();
    if(!c.fallback().empty() || c.add("../remote")) return 7;
    if(!c.add("Actors/First.OGF") || !c.add("Actors/Second.OGF")) return 8;
    if(c.fallback()!="actors\\first" || !c.resolve(42).empty()) return 9;
    if(c.resolve(model_id("actors/second"))!="actors\\second") return 10;
    c.clear(); if(!c.fallback().empty()) return 11;
    return 0;
}
