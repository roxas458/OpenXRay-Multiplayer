#include "oxrmp/endpoint.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <thread>
using namespace oxrmp;
namespace fs=std::filesystem;
int main(int argc,char** argv){
    if(argc!=4)return 1;
    const std::string role=argv[1];const bool host=role=="host",late=role=="late";
    const auto port=static_cast<std::uint16_t>(std::stoul(argv[2]));fs::path dir=argv[3];
    auto mark=[&](const std::string& k){std::ofstream f(dir/k);f<<"ok";};
    auto seen=[&](const std::string& k){return fs::exists(dir/k);};
    auto all=[&](std::string k){return seen("first."+k)&&seen("second."+k)&&seen("late."+k);};
    Profile p{Game::call_of_pripyat,"openxray16:zaton","journal-process",wire_version};
    JournalBook b;const JournalRow root{{7,2000,0},0,QuestPhase::active,true,"Missing patrol","Search the depot"};
    b.rows.push_back(root);auto objective=root;objective.objective=1;objective.title="";objective.description="Reach the shelter";b.rows.push_back(objective);
    for(unsigned i=0;i<150;++i){auto row=root;row.key.received=i;row.selected=false;row.phase=QuestPhase::completed;b.rows.push_back(row);}
    Endpoint ep;bool opened=false,changed=false,fresh=false,joined=false;
    const auto until=std::chrono::steady_clock::now()+std::chrono::seconds(19);
    while(std::chrono::steady_clock::now()<until){
        if(!fresh&&seen("travel")){
            ep.close();if(ep.journal())return 2;
            opened=false;fresh=true;joined=false;p.adapter="openxray16:jupiter";
        }
        if(!opened && (!late||seen("changed")) && (!fresh||host||seen("new-host")) && (host||seen("host"))){
            if(host){
                if(!ep.listen(port,p)||!ep.ready())return 3;
                if(fresh){b.rows.clear();b.omitted=4;} // loaded save has no previous tasks; cap visible
                if(!ep.observe_journal(b)||ep.observe_journal(b))return 4;
                mark(fresh?"new-host":"host");
            }else if(!ep.connect(port,p))return 5;
            opened=true;
        }
        if(opened){
            for(auto& m:ep.poll())if(m.kind==Kind::welcome){if(!ep.ready())return 6;joined=true;}
            if(host&&!fresh&&!changed&&seen("first.seed")&&seen("second.seed")){
                b.rows[1].phase=QuestPhase::completed;b.rows[0].description="Return to the guide";
                b.rows[2].phase=QuestPhase::failed;b.rows.erase(b.rows.end()-1);
                if(!ep.observe_journal(b))return 7;
                changed=true;mark("changed");
            }
            if(!host&&joined){
                if(ep.observe_journal(b))return 8; // never a task writer, even with a ready session.
                auto book=ep.journal();
                if(book&&!fresh){
                    if(book->revision==1){
                        if(late||book->rows.size()!=152||book->rows[1].phase!=QuestPhase::active)return 9;
                        if(!seen(role+".seed"))mark(role+".seed");
                    }else if(book->revision==2){
                        if(book->rows.size()!=151||book->rows[0].description!="Return to the guide"||
                           book->rows[1].phase!=QuestPhase::completed||book->rows[2].phase!=QuestPhase::failed)return 10;
                        if(!seen(role+".updated"))mark(role+".updated");
                    }else return 11;
                }else if(book&&fresh){
                    if(book->revision!=1||book->omitted!=4||!book->rows.empty())return 12;
                    if(!seen(role+".done"))mark(role+".done");
                }
            }
        }
        if(host&&!fresh&&all("updated"))mark("travel");
        if(fresh&&all("done")){ep.close();std::cout<<"journal OK: "<<role<<"\n";return 0;}
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    std::cerr<<role<<" timed out; changed="<<changed<<" destination="<<fresh<<"\n";return 13;
}
