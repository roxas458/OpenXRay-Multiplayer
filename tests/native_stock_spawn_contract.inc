// Deliberately small test doubles; not a runnable xrServer, packet parser or native actor.
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <map>
#include <string>
#include <vector>
using u16=std::uint16_t;
template<class T>using xr_vector=std::vector<T>;
template<class T,class U>T smart_cast(U* value){return dynamic_cast<T>(value);}
constexpr bool TRUE=true,FALSE=false;
constexpr u16 M_SPAWN_OBJECT_PHANTOM=1, M_SPAWN_OBJECT_ASPLAYER=2, M_SPAWN_UPDATE=4;
#define VERIFY(x) assert(x)
struct Flags16 {u16 flags=0;bool is(u16 n)const{return (n&flags)!=0;}void set(u16 n,bool v){flags=v?(flags|n):(flags&~n);}};
struct NET_Packet {struct {unsigned count=0;} B;u16 object=0;bool written_local=false;};
struct xrClientData;
struct CSE_Abstract {
    u16 ID=0, ID_Parent=0xffff;bool net_Processed=false;Flags16 s_flags;xrClientData* owner=nullptr;std::string name;
    virtual ~CSE_Abstract()=default;
    void set_name_replace(const char* x){name=x;}
    void Spawn_Write(NET_Packet& p,bool local){p.object=ID;p.written_local=local;}
    void UPDATE_Write(NET_Packet&){}
};
struct CSE_ALifeObject: CSE_Abstract{
    bool keep=false;std::vector<unsigned char> client_data{1,2};
    bool keep_saved_data_anyway()const{return keep;}
};
struct IClient{unsigned ID;};
struct PlayerState{const char* name;const char* getName()const{return name;}};
struct xrClientData: IClient{CSE_Abstract* owner=nullptr;PlayerState* ps;};
using xrS_entities=std::map<u16,CSE_Abstract*>;
int net_flags(bool a,bool b){return a&&b;}
struct Record{unsigned dest;u16 object;bool written_local;};
struct xrServer{
    xrS_entities entities;xr_vector<u16> conn_spawned_ids;std::vector<Record> sent;unsigned info=0;
    CSE_Abstract* ID_to_entity(u16 id){auto it=entities.find(id);return it==entities.end()?nullptr:it->second;}
    void SendTo(unsigned dest,const NET_Packet& p,int){sent.push_back({dest,p.object,p.written_local});}
    void SendServerInfoToClient(unsigned id){info=id;}
    void Perform_connect_spawn(CSE_Abstract*,xrClientData*,NET_Packet&);void SendConnectionData(IClient*);
};
/* GENERATED_STOCK_METHODS */
int main(){
    xrServer srv;PlayerState hostState{"host"},guestState{"guest"};
    xrClientData host,guest;host.ID=1;host.ps=&hostState;guest.ID=2;guest.ps=&guestState;
    CSE_ALifeObject actor,item,phantom;actor.ID=7;actor.s_flags.set(M_SPAWN_OBJECT_ASPLAYER,true);
    item.ID=2;item.ID_Parent=7;phantom.ID=3;phantom.s_flags.set(M_SPAWN_OBJECT_PHANTOM,true);
    srv.entities={{2,&item},{3,&phantom},{7,&actor}};
    srv.SendConnectionData(&host);
    assert(srv.sent.size()==2 && srv.sent[0].object==7 && srv.sent[1].object==2); // parent before item
    assert(host.owner==&actor && actor.owner==&host && item.owner==&host && actor.name=="host");
    assert(actor.client_data.empty() && item.client_data.empty() && !phantom.owner);
    srv.sent.clear();
    // Existing host-bound objects export as remote. There is NO distinct guest actor.
    srv.SendConnectionData(&guest);
    assert(!guest.owner && host.owner==&actor && actor.owner==&host && srv.info==2 && srv.sent.size()==2);
    for(const auto& row:srv.sent)assert(row.dest==2 && !row.written_local);
    // Simulate ordinary new online world state arriving just before the guest scan.
    CSE_ALifeObject fresh,kept;fresh.ID=9;kept.ID=11;kept.keep=true;srv.entities[9]=&fresh;srv.entities[11]=&kept;
    srv.SendConnectionData(&guest);
    assert(fresh.owner==&guest && fresh.client_data.empty() && kept.owner==&guest && !kept.client_data.empty());
    // If even the canonical actor is not yet attached, this is a destructive
    // attach, not a way to send a guest a read-only world snapshot.
    xrServer early;CSE_ALifeObject unbound;unbound.ID=7;unbound.s_flags.set(M_SPAWN_OBJECT_ASPLAYER,true);
    early.entities[7]=&unbound;early.SendConnectionData(&guest);
    assert(guest.owner==&unbound && unbound.owner==&guest && unbound.name=="guest");
    std::cout<<"PINNED_STOCK_CONNECT_OWNS_NEW_ENTITIES_NO_SECOND_ACTOR_OK\n";
}
