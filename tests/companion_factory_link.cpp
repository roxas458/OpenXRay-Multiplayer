#include "oxrmp/endpoint.hpp"
#include <chrono>
#include <thread>
#include <iostream>
using namespace oxrmp;
#define CHECK(b) do{if(!(b)){std::cerr<<"factory link "<<__LINE__<<": " #b "\n";return 1;}}while(false)
int main(){
    using namespace std::chrono;
    Profile p{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"factory"),wire_version};
    personal::Guid campaign{1,9},story{3,5};const auto fox=*personal::bind_guest(p,campaign,{4,7}),raven=*personal::bind_guest(p,campaign,{8,9});
    Endpoint host,guest;std::uint16_t port=38450;while(port<38490&&!host.listen(port,p))++port;
    CHECK(port<38490&&host.ready()&&guest.connect(port,p));
    auto wait=[&](auto f){auto end=steady_clock::now()+seconds(4);do{host.poll();if(guest.active())for(const auto& m:guest.poll())if(m.kind==Kind::welcome)guest.ready();
        if(f())return true;
        std::this_thread::sleep_for(milliseconds(2));}while(steady_clock::now()<end);return false;};
    CHECK(wait([&]{return host.sync_members().size()==1;}));const auto member=guest.id();
    CHECK(!host.companion_lab_link(member,fox));CHECK(host.companion_configure(campaign,story));
    CHECK(!guest.companion_lab_link(member,fox)&&!host.companion_lab_link(1,fox));
    CHECK(!host.companion_lab_link(member,*personal::bind_guest(p,campaign,story)));
    auto ticket=host.companion_lab_link(member,fox);CHECK(ticket&&host.companion_lab_current(*ticket,fox));
    CHECK(!host.companion_lab_current(*ticket,raven)&&!guest.companion_lab_current(*ticket,fox));
    CHECK(!host.companion_lab_link(member,raven)); // one enrolled player per actual connection
    host.dialogue_barrier(true,true);CHECK(host.companion_lab_current(*ticket,fox));
    host.dialogue_barrier(true);host.dialogue_barrier(false);CHECK(!host.companion_lab_current(*ticket,fox));
    ticket=host.companion_lab_link(member,fox);CHECK(ticket);guest.close();
    CHECK(wait([&]{return host.sync_members().empty();})&&!host.companion_lab_current(*ticket,fox));
    host.close();CHECK(host.listen(port,p,"127.0.0.2")&&host.ready()&&guest.connect(port,p,"127.0.0.2"));
    CHECK(wait([&]{return host.sync_members().size()==1;})&&host.companion_configure(campaign,story));
    CHECK(!host.companion_lab_link(guest.id(),fox)&&!host.companion_lab_current(*ticket,fox));
    std::cout<<"bounded lab link requires exact 127.0.0.1, host, verified live scope and individual\n";
}
