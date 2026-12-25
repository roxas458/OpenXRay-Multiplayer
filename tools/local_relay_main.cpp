#include "oxrmp/endpoint.hpp"
#include <chrono>
#include <csignal>
#include <iostream>
#include <exception>
#include <string>
#include <thread>
namespace {
volatile std::sig_atomic_t stopping=0;
void stop(int) noexcept {stopping=1;}
std::uint16_t port_number(const char* input){
    if(!input||!*input||*input=='0')return 0;
    unsigned n=0;
    for(auto at=input;*at;++at){if(*at<'0'||*at>'9'||n>6553)return 0;n=n*10+unsigned(*at-'0');}
    return n<=65535?static_cast<std::uint16_t>(n):0;
}
}
int main(int argc,char** argv)try{
    if(argc!=4){std::cerr<<"Usage: oxrmp_local_relay <CoP level> <Free Play manifest> <UDP port>\n";return 2;}
    const auto port=port_number(argv[3]);
    if(!port){std::cerr<<"Invalid UDP port\n";return 2;}
    const oxrmp::Profile profile{oxrmp::Game::call_of_pripyat,std::string("openxray16:")+argv[1],argv[2],oxrmp::wire_version};
    oxrmp::Endpoint endpoint;
    if(!endpoint.listen_freeplay_relay(port,profile)){std::cerr<<"Cannot start local relay: check exact Free Play profile and free loopback port\n";return 1;}
    std::signal(SIGINT,stop);std::signal(SIGTERM,stop);
    std::cout<<"OXRMP local Free Play relay on 127.0.0.1:"<<port<<" | level="<<argv[1]<<" | manifest="<<argv[2]
             <<" | protocol="<<unsigned(oxrmp::wire_version)<<" | no host actor, shared campaign, native world or public Internet\n"<<std::flush;
    auto count=endpoint.relay_peer_count();
    while(!stopping&&endpoint.relay_listening()){
        (void)endpoint.poll();
        const auto current=endpoint.relay_peer_count();
        if(current!=count){count=current;std::cout<<"Ready peers: "<<count<<" / 8\n"<<std::flush;}
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    const bool orderly=stopping!=0;endpoint.close();return orderly?0:1;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
