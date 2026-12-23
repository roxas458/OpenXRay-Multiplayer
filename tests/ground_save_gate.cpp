#include "../adapters/openxray16/ground_save_gate.hpp"
#include <cstdlib>
using namespace oxrmp;
static void check(bool yes){if(!yes)std::abort();}
int main(){
    using namespace ground_gate;
    using V=RescueVerb;using P=rescue::Phase;
    // The host and the save-writing guest can keep observing the same native items.
    RescueFrame f{91,17,14,9,0,0,V::seal};
    check(passive(true,P::sealing,f,17,true,true,false));
    check(passive(false,P::idle,f,17,true,true,false));
    f.verb=V::sealed;f.fingerprint=22;check(passive(false,P::idle,f,17,true,true,false));
    f.verb=V::rebind;f.source_generation=7;check(passive(false,P::idle,f,17,true,true,false));
    for(auto phase:{P::idle,P::armed,P::countdown,P::preparing,P::committing,P::recovery})
        check(!passive(true,phase,f,17,true,true,false));
    for(auto verb:{V::ready,V::commit,V::loaded,V::countdown,V::prepare,V::armed,V::death,V::finish,V::missing,V::abort}){
        f.verb=verb; check(!passive(false,P::idle,f,17,true,true,false));
    }
    f.verb=V::seal;f.episode=1; check(!passive(true,P::sealing,f,17,true,true,false));
    f.episode=0; check(!passive(true,P::sealing,f,17,true,true,true));
    check(!passive(true,P::sealing,f,17,true,false,false));
    check(!passive(true,P::sealing,f,17,false,true,false));
    check(!passive(true,P::sealing,f,18,true,true,false));
    f.session=0;check(!passive(true,P::sealing,f,17,true,true,false));

    // Exercise the real Host and Guest state transitions as consumed by the
    // native adapter, not merely a guessed "saving" flag.
    rescue::Host h;
    rescue::Guest members[2];
    check(h.seal(123,456,1,{2},1));
    check(passive(true,h.phase(),h.current(),456,true,true,false));
    auto sealed=h.take();check(sealed.size()==2);
    for(const auto& row:sealed){
        auto& g=members[row.first-1];check(g.receive(row.second));
        check(passive(false,P::idle,g.current(),456,true,true,false));
        auto ack=g.reply(V::sealed,100+row.first);check(bool(ack));
        check(passive(false,P::idle,g.current(),456,true,true,false));
        check(h.receive(row.first,*ack,2));
    }
    for(const auto& row:h.take())check(members[row.first-1].receive(row.second));
    check(!passive(true,h.phase(),h.current(),456,true,true,false));
    auto death=members[1].reply(V::death,102);check(death && h.receive(2,*death,3));
    check(!passive(true,h.phase(),h.current(),456,true,true,false));
    for(const auto& row:h.take()){
        auto& g=members[row.first-1];check(g.receive(row.second));
        check(!passive(false,P::idle,g.current(),456,true,true,false));
    }
}
