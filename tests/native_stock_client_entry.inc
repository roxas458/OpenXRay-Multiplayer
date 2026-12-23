// Contains the unchanged pinned stock startup methods inserted by the runner.
// Explicit doubles for map assets, persistence, native client/server and clock.
// No ENet, engine packet dispatch, level data, actor or real simulator.
#include <cassert>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <stdexcept>
using LPCSTR=const char*;
using shared_str=std::string;
constexpr bool FALSE=false;
#define ZoneScoped ((void)0)
#define R_ASSERT2(b,msg) do { if(!(b)) throw std::runtime_error(msg); } while(false)
#define Msg(...) ((void)0)
#define Log(...) ((void)0)
#define xr_strcmp std::strcmp
template<class T>T* xr_new(){return new T;}
struct {bool isDedicatedServer=false;} GEnv;
struct IGame_Persistent{
    struct params{const char* m_game_type="single";const char* m_alife="alife";}m_game_params;
    int level_id=8,lookups=0;std::string found_name,found_version;bool selected=false;
    void LoadTitle(const char*,bool=true,const std::string& ={}){}
    int Level_ID(const char* n,const char* v,bool set){++lookups;found_name=n;found_version=v;selected=set;return level_id;}
} instance,*g_pGamePersistent=&instance;
struct GameDescriptionData {const char* map_name="jupiter",*map_version="1.0",*download_url="";};
struct game_sv_GameState {
    static std::string parse_level_version(const std::string&){return "1.0";}
    static std::string parse_level_name(const std::string&){return "zaton";}
};
struct State{int changes=0;void SetGameTimeFactor(float){++changes;}};
struct xrServer{
    enum{ErrNoError=0};int starts=0,direct_clients=0;State s;
    inline static unsigned created=0;
    xrServer(){++created;}virtual ~xrServer()=default;
    int Connect(const shared_str&,GameDescriptionData&){++starts;return 0;}
    void SLS_Default(){}
    shared_str level_name(const shared_str&)const{return "zaton";}
    const shared_str& level_version(const shared_str&)const{static const shared_str v="1.0";return v;}
    shared_str const& GetConnectOptions()const{static const shared_str s="zaton/single/alife";return s;}
    void create_direct_client(){++direct_clients;}
    void Update(){}
    State* GetGameState(){return &s;}
};
struct xrGameSpyServer:xrServer{};
struct MissingLocalServer{};
struct ServerSlot {
    xrServer* ptr=nullptr;
    void operator=(xrServer* p){ptr=p;}
    xrServer* operator->()const{if(!ptr)throw MissingLocalServer{};return ptr;}
};
bool psNET_direct_connect=false;
unsigned rescans=0;void rescan_mp_archives(){++rescans;}
struct CLevel{
    ServerSlot Server;GameDescriptionData desc;
    shared_str m_caClientOptions="127.0.0.1/name=test",m_caServerOptions;
    bool net_start_result_total=true,connected_to_server=false,m_bConnectResultReceived=false,deny_m_spawn=true,allow_connect=true;
    int m_connect_server_err=0,connection_calls=0,load_calls=0,checksum_calls=0,disconnects=0;
    // Stock shared_str accepts a null optional download URL.
    struct OptionalString {std::string value;void operator=(const char* s){value=s?s:"";}};
    struct{std::string m_name,m_map_version;OptionalString m_map_download_url;bool m_map_loaded=false;unsigned m_level_geom_crc32=0;}map_data;
    ~CLevel(){delete Server.ptr;}
    void ClientReceive(){m_bConnectResultReceived=true;}
    bool Connect2Server(const char*){++connection_calls;return allow_connect;}
    bool Load(int id){assert(!deny_m_spawn&&id==instance.level_id);++load_calls;return true;}
    void Disconnect(){++disconnects;}
    const GameDescriptionData& get_net_DescriptionData()const{return desc;}
    bool IsGameTypeSingle()const{return false;}
    void CalculateLevelCrc32(){++checksum_calls;}
    const shared_str& name(){static const shared_str z="zaton";return z;}
    bool net_start1();bool net_start2();bool net_start_client2();bool net_start_client3();
};
CLevel* active=nullptr;CLevel& Level(){assert(active);return *active;}
struct game_cl_Single{void SetGameTimeFactor(float);};
/* STOCK_STARTUP */
int main(){
    CLevel cold;active=&cold;
    assert(cold.net_start1()&&cold.net_start2()&&!cold.Server.ptr&&!xrServer::created);
    assert(cold.net_start_client2()&&cold.connection_calls==1&&cold.connected_to_server);
    assert(cold.net_start_client3()&&cold.map_data.m_name=="jupiter"&&cold.map_data.m_map_loaded&&cold.load_calls==1);
    assert(cold.checksum_calls==1&&!cold.deny_m_spawn&&instance.found_name=="jupiter"&&instance.found_version=="1.0"&&instance.selected);
    // Remote map load did not create an ALife owner: local server *access* is
    // detected via a checked fake pointer rather than dereferencing a null.
    game_cl_Single sp;bool setter_needs_server=false;try{sp.SetGameTimeFactor(1.f);}catch(const MissingLocalServer&){setter_needs_server=true;}
    assert(setter_needs_server);
    CLevel missing;instance.level_id=-1;assert(missing.net_start1()&&missing.net_start2()&&missing.net_start_client2());
    assert(!missing.net_start_client3()&&!missing.map_data.m_map_loaded&&missing.deny_m_spawn&&missing.disconnects==1&&!missing.load_calls);
    CLevel offline;offline.allow_connect=false;assert(offline.net_start_client2()&&offline.net_start_client3()&&!offline.load_calls);
    psNET_direct_connect=true;bool direct_needs_server=false;try{cold.net_start_client2();}catch(const MissingLocalServer&){direct_needs_server=true;}
    assert(direct_needs_server&&!cold.Server.ptr);
    CLevel host;active=&host;host.m_caServerOptions="zaton/single/alife";instance.level_id=8;
    assert(host.net_start1()&&host.net_start2()&&host.Server.ptr&&xrServer::created==1&&host.Server->starts==1);
    assert(host.net_start_client2()&&host.Server->direct_clients==1&&host.net_start_client3()&&host.map_data.m_name=="zaton");
    sp.SetGameTimeFactor(2.f);assert(host.Server->s.changes==1);
    std::cout<<"PINNED_REMOTE_ENTRY_NO_LOCAL_SERVER_NATIVE_MAP_STAGE_AND_SP_SETTER_REQUIRES_HOST_OK\n";
}
