#include "oxrmp/endpoint.hpp"
using namespace oxrmp;
int main() {
    for(auto s:{"127.0.0.1","10.1.2.3","172.16.0.1","172.31.0.1","192.168.1.9"})
        if(!local_ipv4(s)) return 1;
    for(auto s:{"0.0.0.0","8.8.8.8","172.32.0.1","192.168.256.1","127.0.0.1x","127.1","localhost","::1","10..1.1","127.00.0.1","010.1.2.3"})
        if(local_ipv4(s)) return 2;
    return local_ipv4(nullptr)?3:0;
}
