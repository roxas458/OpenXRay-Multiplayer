#pragma once
#include <algorithm>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
#include <utility>
// Pure owner-frame domain for the two exact original dynamic topics.
// No remote string, RNG or world effect is accepted by this value layer.
namespace oxrmp::stock_universal {
enum class Category:unsigned char{job=1,information=2};
inline const char* name(Category c){return c==Category::job?"job":c==Category::information?"information":nullptr;}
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
struct Question{
    Category category{};std::string id,label;Cache cache;std::vector<Reply> replies;
    bool operator==(const Question& b)const{return category==b.category&&id==b.id&&label==b.label&&cache==b.cache&&replies==b.replies;}
};
struct Read{
    const void* graph{};std::string community,level,npc_id,npc_label,exit_id,exit_label;
    std::vector<Question> questions;
    bool operator==(const Read& b)const{return graph==b.graph&&community==b.community&&level==b.level&&npc_id==b.npc_id&&npc_label==b.npc_label&&exit_id==b.exit_id&&exit_label==b.exit_label&&questions==b.questions;}
};
inline std::optional<int> priority(const Row& r,std::string_view community,std::string_view level,const std::map<std::string,bool>& info){
    bool pass=std::string_view(r.community)==community;
    const bool all=r.levels.size()==1&&r.levels.front()=="all";
    if(!all&&std::none_of(r.levels.begin(),r.levels.end(),[&](const std::string& value){return std::string_view(value)==level;}))pass=false;
    for(const auto& [flag,required]:r.flags){const auto it=info.find(flag);if(it==info.end())return {};if(it->second!=required)pass=false;}
    return pass?(all?2:3):-1;
}
inline bool valid(const Read& r){
    if(!r.graph||r.questions.size()!=2||r.exit_id.empty()||r.exit_label.empty()||
       r.npc_label.empty()||r.level.empty())return false;
    const auto& group=r.community;
    if(r.npc_id!=(group=="stalker"?"1":group=="bandit"?"2":group=="freedom"?"3":group=="dolg"?"4":""))return false;
    if(r.npc_id.empty()||r.questions[0].category!=Category::job||r.questions[1].category!=Category::information)return false;
    for(const auto& q:r.questions){
        const auto count=q.category==Category::job?15u:63u;
        if(!q.cache.catalogue||!q.cache.table||q.id.empty()||q.label.empty()||q.replies.empty()||
           q.replies.size()>count+6||q.cache.values.size()!=count||
           (!q.cache.owner&&(!q.cache.old.empty()||q.cache.told!=-1||q.cache.ignore!=-1))||
           q.cache.told< -1||q.cache.told>1||q.cache.ignore< -1||q.cache.ignore>1)return false;
        int maximum=-1;for(const auto& [id,p]:q.cache.values){if(p!= -1&&p!=2&&p!=3)return false;maximum=std::max(maximum,p);}
        for(const auto& [id,p]:q.cache.old)if(!q.cache.values.count(id)||(p!= -1&&p!=2&&p!=3))return false;
        unsigned authored=0,more=0,unknown=0;
        for(const auto& reply:q.replies){
            if(reply.id.empty()||reply.key.empty()||reply.label.empty())return false;
            if(reply.authored){const auto p=q.cache.values.find(reply.id);if(q.cache.told==1||p==q.cache.values.end()||p->second<0||p->second!=maximum)return false;++authored;}
            else if(reply.key.find(std::string("dm_")+name(q.category)+"_no_more_")==0)++more;
            else if(reply.key.find(std::string("dm_")+name(q.category)+"_do_not_know_")==0)++unknown;
            else return false;
        }
        const auto real=q.cache.told==1||maximum<0?0u:static_cast<unsigned>(std::count_if(q.cache.values.begin(),q.cache.values.end(),[&](const auto& x){return x.second==maximum;}));
        if(authored!=real||more!=(q.cache.told==1?3u:0u)||unknown!=(maximum<0?3u:0u))return false;
    }
    return true;
}
}
