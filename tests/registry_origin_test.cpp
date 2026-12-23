#include "registry_origin.hpp"
#include <iostream>
using namespace oxrmp;using namespace registry_origin;
#define C(x) do{if(!(x)){std::cerr<<"line "<<__LINE__<<" " #x "\n";return 1;}}while(false)
int main(){
    const Scope scope{{{1,2},{3,4}},{88,89},{222,99,777,2048,9}};
    Row wolf{1,45,57,AgentKind::mutant,101,"dog_weak"};
    Row wolf2{3,78,57,AgentKind::mutant,101,"dog_weak"};
    Trace h,g;
    auto scan=[&](Trace& t){t.begin();C(t.row(1,45,wolf));C(t.row(2,7,{}));C(t.row(3,78,wolf2));C(t.seal(3));return 0;};
    C(!scan(h)&&!scan(g));Lease host,guest;
    C(!guest.lookup(scope,45,wolf)); C(host.install(scope,h)&&guest.install(scope,g));
    auto a=host.lookup(scope,45,wolf),b=guest.lookup(scope,45,wolf);
    C(a&&b&&same_origin(*a,*b));C(!same_origin(*a,*guest.lookup(scope,78,wolf2)));
    auto foreign=scope;++foreign.campaign[0];C(!guest.lookup(foreign,45,wolf));foreign=scope;foreign.base.generation++;
    C(!guest.lookup(foreign,45,wolf));
    auto changed=wolf;changed.section="dog_strong";C(!guest.lookup(scope,45,changed));
    guest.remove(45);C(!guest.lookup(scope,45,wolf)&&guest.lookup(scope,78,wolf2));
    guest.clear();C(!guest.lookup(scope,78,wolf2));
    g.begin();C(g.row(1,45,wolf));C(!g.row(2,45,{}));C(!g.seal(2));C(!guest.install(scope,g));
    g.begin();C(g.row(1,45,wolf));C(!g.seal(2));C(!guest.install(scope,g));
    g.begin();C(!g.row(3,78,wolf2));C(!g.seal(3));
    g.begin();auto malformed=wolf;malformed.section="invalid/section";C(!g.row(1,45,malformed));C(!g.seal(1));
    std::cout<<"capture, ordinal, stored ID, section/class, epoch, bounds and removal\n";
}
