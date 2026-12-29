#pragma once
#include <algorithm>
#include <cstdint>
#include <set>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
#include <utility>
// Pure owner-frame domain for the exact original dynamic topics.
// No remote string, RNG or world effect is accepted by this value layer.
namespace oxrmp::stock_universal {
enum class Category:unsigned char{job=1,information=2,anomalies=3};
inline const char* name(Category c){return c==Category::job?"job":c==Category::information?"information":c==Category::anomalies?"anomalies":nullptr;}
struct Row{
    std::string id,key,community;std::vector<std::string> levels;
    std::vector<std::pair<std::string,bool>> flags;
    std::string smart; // only the original anomalies catalogue uses this extra field
};
struct Cache{
    const void* catalogue{};const void* table{};const void* owner{};
    int told{-1},ignore{-1};std::map<std::string,int> old,values;
    bool operator==(const Cache& b)const{return catalogue==b.catalogue&&table==b.table&&owner==b.owner&&told==b.told&&ignore==b.ignore&&old==b.old&&values==b.values;}
};
struct Reply{
    std::string id,key,label;bool authored{};
    bool operator==(const Reply& b)const{return id==b.id&&key==b.key&&label==b.label&&authored==b.authored;}
};
// Exact host-native terrain identity, not a string or coordinate supplied
// by the guest. The no-terrain sentinel is distinct from an unknown record.
struct Smart{
    const void* npc{};const void* entity{};std::uint16_t id{UINT16_MAX};std::string name;
    bool operator==(const Smart& b)const{return npc==b.npc&&entity==b.entity&&id==b.id&&name==b.name;}
};
inline bool valid(const Smart& s){return s.npc&&(s.id==UINT16_MAX?(!s.entity&&s.name.empty()):(s.id&&s.entity&&!s.name.empty()));}
// Stock CPhraseDialog::SayPhrase iterates its real edges once. The six
// fallback predicates precede all authored rows; an anomaly predicate can
// lower its *own* current priority before later row predicates are evaluated.
struct Anomaly{
    std::map<std::string,int> filled;std::vector<std::string> order;std::set<std::string> masked;
    bool operator==(const Anomaly& b)const{return filled==b.filled&&order==b.order&&masked==b.masked;}
};
struct Decision{std::map<std::string,int> values;std::set<std::string> authored;bool more{},unknown{};};
inline std::optional<Decision> decide_anomalies(const Anomaly& a,int told){
    if(a.filled.size()!=24||a.order.size()!=a.filled.size()||told< -1||told>1)return {};
    int maximum=-1;
    for(const auto& [id,p]:a.filled){if(id.empty()||(p!= -1&&p!=2&&p!=3))return {};maximum=std::max(maximum,p);}
    for(const auto& id:a.masked)if(!a.filled.count(id))return {};
    Decision out{a.filled,{},told==1,maximum<0};
    std::set<std::string> seen;
    for(const auto& id:a.order){
        auto at=out.values.find(id);if(at==out.values.end()||!seen.insert(id).second)return {};
        if(a.masked.count(id)){at->second=-1;continue;}
        if(told==1||at->second<0)continue;
        if(std::none_of(out.values.begin(),out.values.end(),[&](const auto& p){return p.second>at->second;}))out.authored.insert(id);
    }
    return out;
}
struct Question{
    Category category{};std::string id,label;Cache cache;std::vector<Reply> replies;std::optional<Anomaly> anomaly;
    bool operator==(const Question& b)const{return category==b.category&&id==b.id&&label==b.label&&cache==b.cache&&replies==b.replies&&anomaly==b.anomaly;}
};
struct Read{
    const void* graph{};std::string community,level,npc_id,npc_label,exit_id,exit_label;
    std::vector<Question> questions;std::optional<Smart> smart;
    bool operator==(const Read& b)const{return graph==b.graph&&community==b.community&&level==b.level&&npc_id==b.npc_id&&npc_label==b.npc_label&&exit_id==b.exit_id&&exit_label==b.exit_label&&questions==b.questions&&smart==b.smart;}
};
inline std::optional<int> priority(const Row& r,std::string_view community,std::string_view level,const std::map<std::string,bool>& info){
    bool pass=std::string_view(r.community)==community;
    const bool all=r.levels.size()==1&&r.levels.front()=="all";
    if(!all&&std::none_of(r.levels.begin(),r.levels.end(),[&](const std::string& value){return std::string_view(value)==level;}))pass=false;
    for(const auto& [flag,required]:r.flags){const auto it=info.find(flag);if(it==info.end())return {};if(it->second!=required)pass=false;}
    return pass?(all?2:3):-1;
}
inline bool valid(const Read& r){
    if(!r.graph||r.questions.size()!=(r.smart?3u:2u)||r.exit_id.empty()||r.exit_label.empty()||
       r.npc_label.empty()||r.level.empty())return false;
    const auto& group=r.community;
    if(r.npc_id!=(group=="stalker"?"1":group=="bandit"?"2":group=="freedom"?"3":group=="dolg"?"4":""))return false;
    if(r.npc_id.empty()||r.questions.front().category!=Category::job||r.questions.back().category!=Category::information||
       (r.smart&&(group!="stalker"||!valid(*r.smart)||r.questions[1].category!=Category::anomalies)))return false;
    for(const auto& q:r.questions){
        const auto count=q.category==Category::job?15u:q.category==Category::anomalies?24u:63u;
        if(!q.cache.catalogue||!q.cache.table||q.id.empty()||q.label.empty()||q.replies.empty()||
           q.replies.size()>count+6||q.cache.values.size()!=count||
           (!q.cache.owner&&(!q.cache.old.empty()||q.cache.told!=-1||q.cache.ignore!=-1))||
           q.cache.told< -1||q.cache.told>1||q.cache.ignore< -1||q.cache.ignore>1)return false;
        if(bool(q.anomaly)!=(q.category==Category::anomalies))return false;
        int maximum=-1;for(const auto& [id,p]:q.cache.values){if(p!= -1&&p!=2&&p!=3)return false;maximum=std::max(maximum,p);}
        for(const auto& [id,p]:q.cache.old)if(!q.cache.values.count(id)||(p!= -1&&p!=2&&p!=3))return false;
        std::set<std::string> wanted,actual;
        bool want_more=q.cache.told==1,want_unknown=maximum<0;
        if(q.anomaly){
            if(!r.smart||(!r.smart->entity&&!q.anomaly->masked.empty()))return false;
            const auto outcome=decide_anomalies(*q.anomaly,q.cache.told);
            if(!outcome||outcome->values!=q.cache.values)return false;
            wanted=outcome->authored;want_more=outcome->more;want_unknown=outcome->unknown;
        }else if(!want_more&&maximum>=0){
            for(const auto& [id,p]:q.cache.values)if(p==maximum)wanted.insert(id);
        }
        unsigned more=0,unknown=0;
        for(const auto& reply:q.replies){
            if(reply.id.empty()||reply.key.empty()||reply.label.empty())return false;
            if(reply.authored){if(!wanted.count(reply.id)||!actual.insert(reply.id).second)return false;}
            else if(reply.key.find(std::string("dm_")+name(q.category)+"_no_more_")==0)++more;
            else if(reply.key.find(std::string("dm_")+name(q.category)+"_do_not_know_")==0)++unknown;
            else return false;
        }
        if(actual!=wanted||more!=(want_more?3u:0u)||unknown!=(want_unknown?3u:0u))return false;
    }
    return true;
}
}
