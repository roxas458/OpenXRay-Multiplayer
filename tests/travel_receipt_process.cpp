#include "oxrmp/endpoint.hpp"
#include "oxrmp/checkpoint_state.hpp"

#include <chrono>
#include <cstdio>
#include <string>
#include <thread>
using namespace oxrmp;
using Clock=std::chrono::steady_clock;
#define REQUIRE(c) do { if(!(c)){std::fprintf(stderr,"Travel receipt check failed: %s (%d)\n",#c,__LINE__);return 1;} } while(false)

int main(int argc,char** argv){
    REQUIRE(argc==4);
    const bool host=std::string(argv[1])=="host";
    const std::string mode=argv[3];
    REQUIRE(mode=="clean"||mode=="first_both"||mode=="all_departing"||mode=="all_recorded");
    const auto port=static_cast<std::uint16_t>(std::stoul(argv[2]));
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton","travel-close-regression",wire_version};
    const auto level=campaign_level_id(profile.adapter);
    Endpoint link;
    REQUIRE(host?link.listen(port,profile):link.connect(port,profile));
    if(host)REQUIRE(link.ready());
    checkpoint::Host party;
    checkpoint::Guest guest;
    checkpoint::Departure departure;
    std::uint64_t participant=0;
    unsigned staged_saves=0;
    bool confirmed=false;
    const auto limit=Clock::now()+std::chrono::seconds(19);
    while(Clock::now()<limit){
        for(const auto& m:link.poll()){
            if(m.kind==Kind::welcome){REQUIRE(!host&&link.ready());}
            if(m.kind==Kind::sync_command){
                REQUIRE(!host&&m.id==1&&m.sync.level==level);
                switch(guest.receive(m.sync)){
                case checkpoint::Guest::Action::prepare:
                    REQUIRE(guest.acknowledge(SyncVerb::ready)&&link.sync_send(1,guest.last));
                    break;
                case checkpoint::Guest::Action::commit:
                    REQUIRE(++staged_saves==1);
                    departure.stage(false,m.sync,Clock::now());
                    REQUIRE(departure.hold()&&guest.acknowledge(SyncVerb::departing)&&link.sync_send(1,guest.last));
                    break;
                case checkpoint::Guest::Action::release:
                    REQUIRE(!confirmed&&departure.confirm(m.sync));confirmed=true;
                    break;
                default:break;
                }
            }
            if(m.kind==Kind::sync_reply){
                REQUIRE(host&&m.id==participant&&party.receive(m.id,m.sync));
                if(m.sync.verb==SyncVerb::ready){
                    REQUIRE(++staged_saves==1&&party.commit());
                    departure.stage(true,party.frame,Clock::now());
                    REQUIRE(departure.hold()&&link.sync_send(participant,party.frame));
                }else if(m.sync.verb==SyncVerb::departing){
                    auto ack=party.frame;ack.verb=SyncVerb::recorded;
                    REQUIRE(party.count(SyncVerb::departing)==1&&link.sync_send(participant,ack));
                }else REQUIRE(false);
            }
        }
        const auto members=link.sync_members();
        if(host&&!participant&&members.size()==1){
            participant=members.front();
            REQUIRE(party.begin({99,1,level,44,55,SyncVerb::prepare},members)&&link.sync_send(participant,party.frame));
        }
        if(departure.take(link.is_ready(),host&&!members.empty(),Clock::now())){
            REQUIRE(staged_saves==1&&!departure.take(false,false,Clock::now()));
            if(host)REQUIRE(party.count(SyncVerb::departing)==(mode=="all_departing"?0u:1u));
            if(!host)REQUIRE(confirmed==(mode=="clean"||mode=="first_both"));
            std::printf("TRAVEL_RELEASED_ONCE role=%s verified=%u recorded=%d\n",host?"host":"guest",party.count(SyncVerb::departing),int(confirmed));
            link.close();return 0;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    std::fprintf(stderr,"Timed out: host=%d staged=%u recorded=%d\n",int(host),staged_saves,int(confirmed));return 2;
}
