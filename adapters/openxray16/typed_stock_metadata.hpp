#pragma once
#include "typed_stock_quest.hpp"
#include "stock_dialogue_graph.hpp"
#include "PhraseDialog.h"
#include "InfoPortion.h"
#include "GameTask.h"
#include "xrUICore/XML/xrUIXmlParser.h"
#include "xrUICore/XML/UITextureMaster.h"
#include <cstdlib>
#include <typeinfo>
#include <utility>
namespace oxrmp::typed_stock_quest::metadata {
inline bool same_text(const char* actual,const std::string& expected){return actual&&expected==actual;}
inline std::optional<std::vector<std::string>> sequence(const CUIXml& xml,CONST_XML_NODE node,const char* tag){
    const auto n=xml.GetNodesNum(node,tag);if(n>32)return {};
    std::vector<std::string> out;out.reserve(n);for(std::size_t i=0;i<n;++i){const auto* p=xml.Read(node,tag,i,nullptr);if(!p||!id(p))return {};out.emplace_back(p);}return out;
}
inline bool absent(const CUIXml& xml,CONST_XML_NODE node,std::initializer_list<const char*> tags){for(const auto* tag:tags)if(xml.GetNodesNum(node,tag))return false;return true;}
struct StaticDialogue{std::string dialogue,text,info;std::vector<std::string> have,lacks;std::string condition,action;};
// CPhraseDialog::Load calls Lua init_func when no phrase_list. Inspect the
// ACTUAL indexed source first, require one static terminal root, unique ID,
// no automatic replies or unknown action callbacks. No source-root changes.
inline std::optional<StaticDialogue> dialogue_xml(const CUIXml& xml,CONST_XML_NODE node,std::string dialog,bool inspect_scripts=false){
    if(!node||xml.IsErrored()||!id(dialog)||!same_text(xml.ReadAttrib(node,"id",nullptr),dialog)||
       !absent(xml,node,{"init_func","action","give_info","disable_info","script_text"})||xml.GetNodesNum(node,"phrase_list")!=1)return {};
    const auto list=xml.NavigateToNode(node,"phrase_list",0);
    if(!list||xml.GetNodesNum(list,"phrase")!=1)return {};
    const auto phrase=xml.NavigateToNode(list,"phrase",0);
    if(!phrase||!same_text(xml.ReadAttrib(phrase,"id",nullptr),"0")||!absent(xml,phrase,{"next","precondition","disable_info","script_text"}))return {};
    const auto* text=xml.Read(phrase,"text",0,nullptr);
    if(!text||!*text||std::string_view(text).size()>journal_description_max||xml.GetNodesNum(phrase,"text")!=1)return {};
    auto give=sequence(xml,phrase,"give_info");auto dh=sequence(xml,node,"has_info"),dl=sequence(xml,node,"dont_has_info"),ph=sequence(xml,phrase,"has_info"),pl=sequence(xml,phrase,"dont_has_info");
    if(!give||give->size()!=1||!dh||!dl||!ph||!pl)return {};
    auto preconditions=sequence(xml,node,"precondition"),actions=sequence(xml,phrase,"action");
    if(!preconditions||!actions||preconditions->size()>1||actions->size()>1||
       (!inspect_scripts&&(!preconditions->empty()||!actions->empty())))return {};
    auto have=std::move(*dh),lacks=std::move(*dl);have.insert(have.end(),ph->begin(),ph->end());lacks.insert(lacks.end(),pl->begin(),pl->end());
    return StaticDialogue{std::move(dialog),text,(*give)[0],std::move(have),std::move(lacks),preconditions->empty()?"":preconditions->front(),actions->empty()?"":actions->front()};
}
template<class Rows> std::optional<std::vector<std::string>> strings(const Rows& rows){if(rows.size()>32)return {};std::vector<std::string> out;for(const auto& row:rows){if(!row.c_str()||!id(row.c_str()))return {};out.emplace_back(row.c_str());}return out;}
inline bool loaded_dialogue(const CPhraseDialog& d,const StaticDialogue& x){
    if(typeid(d)!=typeid(CPhraseDialog)||!d.GetDialogID().c_str()||d.GetDialogID()!=x.dialogue.c_str())return false;
    const auto* data=d.get_sd();if(!data||!data->IsLoaded()||data->m_PhraseGraph.vertices().size()!=1)return false;
    const auto* root=data->m_PhraseGraph.vertex("0");if(!root||!root->edges().empty())return false;
    auto* p=root->data();if(!p||typeid(*p)!=typeid(CPhrase)||p->IsDummy()||p->GetID()!="0"||p->OXRMP_HasDynamicText()||!same_text(p->GetText(),x.text))return false;
    const auto& dialog=data->m_ScriptDialogHelper;const auto* phrase=p->GetScriptHelper();
    if(!phrase||typeid(dialog)!=typeid(CDialogScriptHelper)||typeid(*phrase)!=typeid(CDialogScriptHelper)||
       (dialog.OXRMP_ContextFlags()&~13u)||(phrase->OXRMP_ContextFlags()&~30u))return false;
    const auto pre=strings(dialog.Preconditions()),act=strings(phrase->Actions());
    if(!pre||!act||*pre!=(x.condition.empty()?std::vector<std::string>{}:std::vector<std::string>{x.condition})||
       *act!=(x.action.empty()?std::vector<std::string>{}:std::vector<std::string>{x.action}))return false;
    auto give=strings(phrase->OXRMP_GiveInfos());auto dh=strings(dialog.OXRMP_HasInfos()),dl=strings(dialog.OXRMP_LacksInfos()),ph=strings(phrase->OXRMP_HasInfos()),pl=strings(phrase->OXRMP_LacksInfos());
    if(!give||give->size()!=1||give->front()!=x.info||!dh||!dl||!ph||!pl)return false;
    dh->insert(dh->end(),ph->begin(),ph->end());dl->insert(dl->end(),pl->begin(),pl->end());return *dh==x.have&&*dl==x.lacks;
}
// Static original graph. Only the exact passive silent-pair hub and the original Kovalsky return-menu may cycle;
// stock AddPhrase stops recursion on an already inserted original vertex.
inline std::optional<stock_dialogue::Graph> dialogue_graph_xml(const CUIXml& xml,CONST_XML_NODE node,std::string dialog,bool generic_npc_opening=false){
    if(!node||xml.IsErrored()||!id(dialog)||!same_text(xml.ReadAttrib(node,"id",nullptr),dialog)||
       !absent(xml,node,{"init_func","give_info","disable_info","script_text"})||xml.GetNodesNum(node,"phrase_list")!=1||
       xml.GetNodesNum(node,"caption")>1)return {};
    auto have=sequence(xml,node,"has_info"),lacks=sequence(xml,node,"dont_has_info"),pre=sequence(xml,node,"precondition"),topic_actions=sequence(xml,node,"action");
    const auto list=xml.NavigateToNode(node,"phrase_list",0);if(!list||!have||!lacks||!pre||!topic_actions||topic_actions->size()>1||pre->size()>stock_dialogue::condition_limit)return {};
    const auto count=xml.GetNodesNum(list,"phrase");const auto* inquiry=stock_quest_inquiry::find(dialog);
    if(!count||count>(inquiry?inquiry->nodes:stock_kovalsky::node_limit(dialog)))return {};
    const auto* caption=xml.Read(node,"caption",0,nullptr);
    stock_dialogue::Graph out{std::move(dialog),caption?caption:"",xml.ReadAttribInt(node,"priority",0),std::move(*have),std::move(*lacks),std::move(*pre),{},topic_actions->empty()?"":topic_actions->front()};
    out.generic_npc_opening=generic_npc_opening;
    for(std::size_t i=0;i<count;++i){
        const auto n=xml.NavigateToNode(list,"phrase",i);if(!n||!absent(xml,n,{"script_text"})||
           xml.GetNodesNum(n,"text")!=1||xml.GetNodesNum(n,"goodwill")>1||xml.ReadInt(n,"goodwill",0,-10000)!=-10000||xml.GetNodesNum(n,"is_final")>1)return {};
        const auto* key=xml.ReadAttrib(n,"id",nullptr);const auto* text=xml.Read(n,"text",0,"");const auto finalizer=xml.ReadInt(n,"is_final",0,0);
        auto h=sequence(xml,n,"has_info"),l=sequence(xml,n,"dont_has_info"),p=sequence(xml,n,"precondition"),give=sequence(xml,n,"give_info"),edges=sequence(xml,n,"next"),actions=sequence(xml,n,"action"),disable=sequence(xml,n,"disable_info");
        if(!key||!text||!h||!l||!p||!give||!edges||!actions||!disable||disable->size()>1||actions->size()>(out.id=="jup_b217_stalker_tech_main_info"&&std::string_view(key)=="0"?3u:1u)||
           p->size()>stock_dialogue::condition_limit||give->size()>story_give_limit||(give->size()>1&&!actions->empty()&&!edges->empty())||(finalizer!=0&&finalizer!=1))return {};
        // Only the original terminal stock close may accompany a checked
        // removal; the graph/provider still prove the actual Lua shape.
        const bool terminal_close=!actions->empty()&&actions->front()=="dialogs.break_dialog"&&edges->empty();
        if(!disable->empty()&&((!actions->empty()&&!terminal_close)||std::find(give->begin(),give->end(),disable->front())!=give->end()))return {};
        std::vector<std::string> more;if(give->size()>1)more.assign(give->begin()+1,give->end());
        out.nodes.push_back({key,text,*text?"?":"",std::move(*h),std::move(*l),std::move(*p),give->empty()?"":give->front(),std::move(*edges),finalizer==1,actions->empty()?"":actions->front(),disable->empty()?"":disable->front(),std::move(more)});
        if(actions->size()>1)out.nodes.back().more_actions.assign(actions->begin()+1,actions->end());
    }
    stock_dialogue::strip_dormant_leaves(out); // stock root-recursive loader omits isolated empty XML dummy rows
    return stock_dialogue::roles(out)?std::optional<stock_dialogue::Graph>(std::move(out)):std::nullopt;
}
inline bool helper_exact(const CDialogScriptHelper& helper,const std::vector<std::string>& have,const std::vector<std::string>& lacks,const std::vector<std::string>& pre,const std::string& info,const std::string& action={},const std::string& disable={},const std::vector<std::string>& more_info={},const std::vector<std::string>& more_actions={}){
    if(typeid(helper)!=typeid(CDialogScriptHelper)||(helper.OXRMP_ContextFlags()&~63u))return false;
    const auto h=strings(helper.OXRMP_HasInfos()),l=strings(helper.OXRMP_LacksInfos()),p=strings(helper.Preconditions()),g=strings(helper.OXRMP_GiveInfos()),a=strings(helper.Actions()),d=strings(helper.OXRMP_DisableInfos());
    auto expected_give=info.empty()?std::vector<std::string>{}:std::vector<std::string>{info};
    expected_give.insert(expected_give.end(),more_info.begin(),more_info.end());
    auto expected_actions=action.empty()?std::vector<std::string>{}:std::vector<std::string>{action};
    expected_actions.insert(expected_actions.end(),more_actions.begin(),more_actions.end());
    return h&&l&&p&&g&&a&&d&&*a==expected_actions&&*h==have&&*l==lacks&&*p==pre&&
           *g==expected_give&&*d==(disable.empty()?std::vector<std::string>{}:std::vector<std::string>{disable});
}
inline bool loaded_graph(const CPhraseDialog& actual,const stock_dialogue::Graph& g){
    if(!stock_dialogue::roles(g)||typeid(actual)!=typeid(CPhraseDialog)||actual.GetDialogID()!=g.id.c_str())return false;
    const auto* data=actual.get_sd();if(!data||!data->IsLoaded()||data->m_iPriority!=g.priority||
       g.caption!=(data->m_sCaption.c_str()?data->m_sCaption.c_str():"")||data->m_PhraseGraph.vertices().size()!=g.nodes.size()||
       !helper_exact(data->m_ScriptDialogHelper,g.have,g.lacks,g.conditions,"",g.topic_action))return false;
    for(const auto& n:g.nodes){
        const auto* v=data->m_PhraseGraph.vertex(n.id.c_str());if(!v)return false;
        auto* p=v->data();if(!p||typeid(*p)!=typeid(CPhrase)||p->IsDummy()!=n.text.empty()||p->OXRMP_HasDynamicText()||p->GetID()!=n.id.c_str()||
           !same_text(p->GetText(),n.text)||p->GoodwillLevel()!=-10000||p->IsFinalizer()!=n.finalizer||!p->GetScriptHelper()||
           !helper_exact(*p->GetScriptHelper(),n.have,n.lacks,n.conditions,n.info,n.action,n.disable,n.more_info,n.more_actions)||v->edges().size()!=n.next.size())return false;
        std::set<std::string> actual_edges;for(const auto& e:v->edges()){const auto* id=e.vertex_id().c_str();if(!id||!actual_edges.insert(id).second)return false;}
        if(actual_edges!=std::set<std::string>(n.next.begin(),n.next.end()))return false;
    }
    return true;
}
// A known infoportion is a source of original dialogue IDs, not an instruction
// to grant it again. Other actions/articles/tasks on an already-received
// portion are never executed while reading the catalogue.
inline std::optional<std::vector<std::string>> unlock_names(const CUIXml& xml,CONST_XML_NODE node,const std::string& expected){
    if(!node||xml.IsErrored()||!id(expected)||!same_text(xml.ReadAttrib(node,"id",nullptr),expected))return {};
    return sequence(xml,node,"dialog");
}
// Exact actual installed index lookup. Distinguish no row from an absent
// catalogue, malformed index, duplicate selected ID, or conflicting native
// lookup. GetById is never called on an uninitialized vector.
struct InfoCatalogue{
    const void* identity{};std::size_t count{};const ITEM_DATA* row{};
    bool operator==(const InfoCatalogue& b)const{return std::tie(identity,count,row)==std::tie(b.identity,b.count,b.row);}
};
template<class Catalogue>std::optional<InfoCatalogue> info_catalogue(const std::string& flag){
    const auto* identity=Catalogue::OXRMP_IndexIdentity();const auto count=Catalogue::OXRMP_IndexCount();
    if(!identity||!count||count>8192||!id(flag))return {};
    const ITEM_DATA* one=nullptr;
    for(std::size_t i=0;i<count;++i){
        const auto* item=Catalogue::GetByIndex(static_cast<int>(i),true);
        if(!item||!item->id.c_str()||!item->id.size()||item->index!=static_cast<int>(i)||!item->_xml)return {};
        if(flag==item->id.c_str()){if(one)return {};one=item;}
    }
    if(Catalogue::GetById(flag.c_str(),true)!=one||Catalogue::OXRMP_IndexIdentity()!=identity||Catalogue::OXRMP_IndexCount()!=count)return {};
    return InfoCatalogue{identity,count,one};
}
inline bool loaded_unlocks(const CInfoPortion& p,const std::vector<std::string>& names){
    if(!p.get_sd()||!p.get_sd()->IsLoaded())return false;
    const auto loaded=strings(p.DialogNames());return loaded&&*loaded==names;
}
// Copy only the exact installed canonical story rows. No private guest info
// registry, no lazy row construction. Null/null means stock has no received
// rows (known empty), not permission to read an unverified owner.
template<class Rows> std::optional<stock_dialogue::InfoFlags> campaign_info_flags(const Rows* canonical,const Rows* installed){
    if(canonical!=installed||(canonical&&canonical->size()>8192))return {};
    stock_dialogue::InfoFlags known;
    if(canonical)for(const auto& row:*canonical)
        if(!row.info_id.c_str()||!id(row.info_id.c_str())||!known.emplace(row.info_id.c_str()).second)return {};
    return known;
}
// Exact actual ordered known-info records, including original receive
// times. Removing one flag must preserve all other native records, not just
// the set of their identifiers.
using InfoRows=std::vector<std::pair<std::string,std::uint64_t>>;
template<class Rows> std::optional<InfoRows> campaign_info_rows(const Rows* canonical,const Rows* installed){
    if(canonical!=installed||(canonical&&canonical->size()>8192))return {};
    InfoRows known;std::set<std::string> seen;
    if(canonical)for(const auto& row:*canonical){
        if(!row.info_id.c_str()||!id(row.info_id.c_str())||!seen.insert(row.info_id.c_str()).second)return {};
        known.emplace_back(row.info_id.c_str(),row.receive_time);
    }
    return known;
}
// The stock OnReceiveInfo appends a real INFO_DATA with game time. Preserve
// all original ordered timestamps and accept only that one appended flag.
inline bool exact_info_append(const InfoRows& before,const InfoRows& after,std::string_view flag,
                              std::uint64_t earliest,std::uint64_t latest){
    return id(flag)&&before.size()<8192&&after.size()==before.size()+1&&
        std::none_of(before.begin(),before.end(),[&](const auto& row){return row.first==flag;})&&
        std::equal(before.begin(),before.end(),after.begin())&&after.back().first==flag&&
        after.back().second>=earliest&&after.back().second<=latest;
}
// Stock SendInfo iterates its real loaded vector in original order.
// A complete proof is the exact retained INFO_DATA prefix + every appended
// output (no additional/held/duplicate flag). The stock owner frame's game
// clock brackets the whole loop and each appended timestamp is monotone.
inline bool exact_info_appends(const InfoRows& before,const InfoRows& after,std::string_view first,
                               const std::vector<std::string>& additional,std::uint64_t earliest,std::uint64_t latest){
    if(additional.size()>=task_signal_limit||before.size()+1+additional.size()>8192||
       after.size()!=before.size()+1+additional.size()||!std::equal(before.begin(),before.end(),after.begin()))return false;
    std::set<std::string_view> new_flags;
    auto previous=earliest;
    for(std::size_t i=0;i<1+additional.size();++i){
        const std::string_view flag=i?std::string_view(additional[i-1]):first;
        const auto& row=after[before.size()+i];
        if(!id(flag)||!new_flags.insert(flag).second||
           std::any_of(before.begin(),before.end(),[&](const auto& old){return old.first==flag;})||
           row.first!=flag||row.second<previous||row.second>latest)return false;
        previous=row.second;
    }
    return true;
}
inline std::optional<InfoRows> remove_info_row(const InfoRows& before,std::string_view flag){
    if(!id(flag)||before.size()>8192)return {};
    InfoRows after=before;
    const auto row=std::find_if(after.begin(),after.end(),[&](const auto& entry){return entry.first==flag;});
    if(row==after.end())return {};
    after.erase(row);
    if(std::any_of(after.begin(),after.end(),[&](const auto& entry){return entry.first==flag;}))return {};
    return after;
}
template<class Rows,class NpcTopics,class Read> std::optional<std::vector<shared_str>> campaign_topics(
    const Rows* canonical,const Rows* installed,const NpcTopics& npc,Read&& read){
    if(canonical!=installed||(canonical&&canonical->size()>8192)||npc.size()>64)return {};
    std::vector<shared_str> out;std::set<std::string> seen,flags;
    const auto append=[&](const char* key){
        if(!key||!id(key))return false;
        if(seen.emplace(key).second){if(out.size()>=stock_dialogue::topic_source_limit)return false;out.emplace_back(key);}
        return true;
    };
    if(canonical)for(const auto& row:*canonical){
        if(!row.info_id.c_str()||!id(row.info_id.c_str())||!flags.emplace(row.info_id.c_str()).second)return {};
        const auto unlocked=read(row.info_id);if(!unlocked)return {};
        for(const auto& key:*unlocked)if(!append(key.c_str()))return {};
    }
    for(const auto& key:npc)if(!append(key.c_str()))return {};
    return out;
}
// Exact loaded info data. DialogNames are passive stock catalogue unlocks,
// not invoked now. Encyclopedia/disable/additional tasks/Lua are unsupported.
inline std::optional<std::vector<std::string>> info(const CInfoPortion& p){
    const auto* data=p.get_sd();if(!data||!data->IsLoaded()||typeid(data->m_InfoScriptHelper)!=typeid(CDialogScriptHelper)||
       data->m_InfoScriptHelper.OXRMP_ContextFlags()||!p.DisableInfos().empty()||!p.Articles().empty()||!p.ArticlesDisable().empty()||
       p.GameTasks().size()>1||!strings(p.DialogNames()))return {};
    return strings(p.GameTasks());
}
// Only loaded original pure InfoPortion data may witness a narrative
// action that does not create/settle any task. The indexed source cookie
// is supplied independently by the verified current native catalogue.
inline std::optional<std::vector<std::string>> narrative_xml(const CUIXml& xml,CONST_XML_NODE node,const std::string& flag){
    const auto names=unlock_names(xml,node,flag);
    if(!names||!absent(xml,node,{"task","disable","article","article_disable","precondition","action","has_info","dont_has_info","give_info","disable_info","script_text"}))return {};
    return names;
}
inline std::optional<StoryInfo> narrative_info(const void* index,const CInfoPortion& portion,const std::vector<std::string>& source){
    const auto tasks=info(portion);if(!tasks||!tasks->empty()||!loaded_unlocks(portion,source))return {};
    StoryInfo out{index,portion.get_sd(),source};
    return valid(out)?std::optional<StoryInfo>(std::move(out)):std::nullopt;
}
// CoP's stock shared loader leaves a missing InfoPortion entirely empty
// and marks its real data loaded. The caller proves actual catalogue
// absence before and after Load; a cached nonempty resource is not a
// symbolic flag and never accepted.
inline std::optional<StoryInfo> symbolic_info(const InfoCatalogue& catalogue,const CInfoPortion& portion){
    if(catalogue.row||!catalogue.identity||!catalogue.count)return {};
    const auto tasks=info(portion);if(!tasks||!tasks->empty()||!portion.DialogNames().empty())return {};
    StoryInfo out{nullptr,portion.get_sd(),{},catalogue.identity,catalogue.count};
    return valid(out)?std::optional<StoryInfo>(std::move(out)):std::nullopt;
}
// Stock GameTask::Load supports an explicit legacy texture rectangle or
// a named rectangle from the already installed UITextureMaster registry.
// Inspect only those local facts; no texture creation/loading, lookup with
// assert fallback, Lua or guessed UI paths.
inline std::optional<TaskIcon> task_icon(const CUIXml& xml,CONST_XML_NODE objective){
    const auto* source=xml.Read(objective,"icon",0,nullptr);
    if(!source||!texture_id(source))return {};
    TaskIcon icon;icon.source=source;
    if(xr_stricmp(source,"ui\\ui_icons_task")==0){
        icon.texture=source;
        static constexpr std::array<const char*,4> fields{"x","y","width","height"};
        for(std::size_t n=0;n<fields.size();++n){
            const auto* literal=xml.ReadAttrib(objective,"icon",0,fields[n],nullptr);
            if(!literal||!*literal||std::string_view(literal).size()>32)return {};
            char* end=nullptr;const auto value=std::strtod(literal,&end);
            if(end==literal||*end||!std::isfinite(value)||value<0.||value>32768.)return {};
            const auto actual=xml.ReadAttribFlt(objective,"icon",0,fields[n]);
            if(actual!=static_cast<float>(value))return {};
            icon.rect[n]=actual;
        }
    }else{
        TEX_INFO entry{};
        if(!CUITextureMaster::FindItem(shared_str(source),entry)||!entry.file.c_str())return {};
        icon.texture=entry.file.c_str();
        // Same stock rectangle conversion, retaining the original atlas
        // origin and converting rb to width/height (not right/bottom).
        icon.rect={entry.rect.x1,entry.rect.y1,entry.rect.x2-entry.rect.x1,entry.rect.y2-entry.rect.y1};
    }
    return valid(icon)?std::optional<TaskIcon>(std::move(icon)):std::nullopt;
}
inline bool loaded_icon(const CGameTask& task,const std::optional<TaskIcon>& expected){
    if(!expected)return !task.m_icon_texture_name.size(); // unused rect need not be initialized
    return valid(*expected)&&same_text(task.m_icon_texture_name.c_str(),expected->texture)&&
        std::array<float,4>{task.m_icon_rect.x1,task.m_icon_rect.y1,task.m_icon_rect.x2,task.m_icon_rect.y2}==expected->rect;
}
struct TaskXml{std::string task,title,text,complete_info;std::uint32_t priority{};std::string fail_info{};std::vector<std::string> complete_additional{};std::optional<TaskIcon> icon{};std::optional<TaskMapSource> map{};std::vector<std::string> fail_additional{};TaskSignals signals{};};
// Scan bounded actual stock game_tasks.xml by local registry ID; no root
// override, task construction, functor lookup or arbitrary task selection.
inline std::optional<TaskXml> task_xml(const CUIXml& xml,std::string task){
    if(!id(task)||xml.IsErrored()||!xml.GetRoot())return {};
    const auto count=xml.GetNodesNum(xml.GetRoot(),"game_task");if(count>4096)return {};
    XML_NODE node=nullptr;
    for(std::size_t i=0;i<count;++i){const auto e=xml.NavigateToNode(xml.GetRoot(),"game_task",i);if(e&&same_text(xml.ReadAttrib(e,"id",nullptr),task)){if(node)return {};node=e;}}
    if(!node||xml.GetNodesNum(node,"objective")!=1||xml.GetNodesNum(node,"title")!=1)return {};
    const auto objective=xml.NavigateToNode(node,"objective",0);if(!objective||xml.GetNodesNum(objective,"text")!=1||xml.GetNodesNum(objective,"icon")>1||
       !absent(xml,objective,{"function_complete","function_fail","function_call_complete","function_call_fail","article"}))return {};
    std::optional<TaskIcon> icon;
    if(xml.GetNodesNum(objective,"icon")){icon=task_icon(xml,objective);if(!icon)return {};}
    std::optional<TaskMapSource> map;
    const auto location_count=xml.GetNodesNum(objective,"map_location_type"),story_count=xml.GetNodesNum(objective,"object_story_id"),hidden_count=xml.GetNodesNum(objective,"map_location_hidden");
    if(location_count!=story_count||location_count>1||hidden_count>1)return {};
    if(location_count){
        const auto* type=xml.Read(objective,"map_location_type",0,nullptr);
        const auto* story=xml.Read(objective,"object_story_id",0,nullptr);
        const auto* hint=xml.ReadAttrib(objective,"map_location_type",0,"hint",nullptr);
        const auto* hidden=xml.Read(objective,"map_location_hidden",0,nullptr);
        if(!type||!story||(hidden_count&&(!hidden||!(std::string_view(hidden)=="0"||std::string_view(hidden)=="1"))))return {};
        map=TaskMapSource{type,story,hint?hint:"",!xml.ReadInt(objective,"map_location_hidden",0,0)};
        if(!valid(*map))return {};
    }
    auto complete=sequence(xml,objective,"infoportion_complete"),fail=sequence(xml,objective,"infoportion_fail");
    const auto complete_effect=sequence(xml,objective,"infoportion_set_complete"),fail_effect=sequence(xml,objective,"infoportion_set_fail");
    if(!complete_effect||!fail_effect||complete_effect->size()>task_signal_limit||fail_effect->size()>task_signal_limit)return {};
    TaskSignals signals{complete_effect->empty()?"":complete_effect->front(),fail_effect->empty()?"":fail_effect->front()};
    if(!complete_effect->empty())signals.complete_additional.assign(complete_effect->begin()+1,complete_effect->end());
    if(!fail_effect->empty())signals.fail_additional.assign(fail_effect->begin()+1,fail_effect->end());
    const auto title=xml.Read(node,"title",0,nullptr),text=xml.Read(objective,"text",0,nullptr);
    // Stock UpdateState tests failure before the exact conjunction of
    // complete-info flags. Keep the native ordered literals; no ambiguous
    // duplicate or unreviewed secondary information effect is supported.
    if(!complete||complete->empty()||complete->size()>completion_limit||!fail||fail->size()>completion_limit||
       !title||!*title||!text||!*text||std::string_view(title).size()>journal_title_max||std::string_view(text).size()>journal_description_max)return {};
    CompletionWitness conditions{std::vector<std::string>(complete->begin()+1,complete->end()),{}},failure;
    if(!fail->empty())failure.additional.assign(fail->begin()+1,fail->end());
    const std::string first_fail=fail->empty()?"":fail->front();
    if(!completion_valid(complete->front(),conditions)||!failure_valid(first_fail,failure)||
       failure_overlaps(first_fail,failure,complete->front(),conditions)||!valid_task_signals(signals,complete->front(),conditions,first_fail,failure))return {};
    return TaskXml{std::move(task),title,text,complete->front(),static_cast<std::uint32_t>(xml.ReadAttribInt(node,"prio",-1)),first_fail,std::move(conditions.additional),std::move(icon),std::move(map),std::move(failure.additional),signals};
}
struct TaskFlags{std::string complete_info,fail_info;CompletionWitness completion{},failure{};TaskSignals signals{};};
// Read the actual loaded objective's flags, separately from the XML proof.
// A distinct active task may coexist only if BOTH native terminal predicates
// are dormant, with no timer or unknown Lua. Bounded actual dormant
// output lists are preserved, not executed.
inline std::optional<TaskFlags> loaded_flags(const CGameTask& task){
    const auto complete=strings(task.OXRMP_TypedCompleteInfos()),fail=strings(task.OXRMP_TypedFailInfos());
    const auto complete_effect=strings(task.OXRMP_TypedCompleteEffects()),fail_effect=strings(task.OXRMP_TypedFailEffects());
    if(!complete_effect||!fail_effect||complete_effect->size()>task_signal_limit||fail_effect->size()>task_signal_limit)return {};
    TaskSignals signals{complete_effect->empty()?"":complete_effect->front(),fail_effect->empty()?"":fail_effect->front()};
    if(!complete_effect->empty())signals.complete_additional.assign(complete_effect->begin()+1,complete_effect->end());
    if(!fail_effect->empty())signals.fail_additional.assign(fail_effect->begin()+1,fail_effect->end());
    if(!complete||complete->empty()||complete->size()>completion_limit||!fail||fail->size()>completion_limit)return {};
    CompletionWitness conditions{std::vector<std::string>(complete->begin()+1,complete->end()),{}},failure;
    if(!fail->empty())failure.additional.assign(fail->begin()+1,fail->end());
    const std::string first_fail=fail->empty()?"":fail->front();
    if(!completion_valid(complete->front(),conditions)||!failure_valid(first_fail,failure)||
       failure_overlaps(first_fail,failure,complete->front(),conditions)||!valid_task_signals(signals,complete->front(),conditions,first_fail,failure))return {};
    return TaskFlags{complete->front(),first_fail,std::move(conditions),std::move(failure),signals};
}
// All held prerequisite values are part of the one-shot witness. A pure
// root is dormant only when its completion conjunction is not yet true
// and the optional earlier failure conjunction is false.
template<class Known>std::optional<TaskFlags> dormant_flags(TaskFlags flags,Known&& known){
    if(!flags.completion.held.empty()||!flags.failure.held.empty()||
       !completion_valid(flags.complete_info,flags.completion)||!failure_valid(flags.fail_info,flags.failure)||
       failure_overlaps(flags.fail_info,flags.failure,flags.complete_info,flags.completion)||!valid_task_signals(flags.signals,flags.complete_info,flags.completion,flags.fail_info,flags.failure))return {};
    if(known(flags.complete_info))flags.completion.held.push_back(flags.complete_info);
    for(const auto& flag:flags.completion.additional)if(known(flag))flags.completion.held.push_back(flag);
    if(!flags.fail_info.empty()&&known(flags.fail_info))flags.failure.held.push_back(flags.fail_info);
    for(const auto& flag:flags.failure.additional)if(known(flag))flags.failure.held.push_back(flag);
    // Both predicates must still be false; a completely held failure
    // conjunction must resolve through stock UpdateState, never an offer.
    if(!completion_valid(flags.complete_info,flags.completion)||!failure_valid(flags.fail_info,flags.failure))return {};
    return flags;
}
template<class Known>std::optional<TaskFlags> dormant_info(const CGameTask& task,Known&& known){
    if(task.GetObjectivesCount(false)!=1||task.OXRMP_TypedOpaqueSideEffects()||
       task.m_ReceiveTime!=task.m_TimeToComplete||task.m_ReceiveTime!=task.m_timer_finish)return {};
    const auto flags=loaded_flags(task);
    if(!flags)return {};
    return dormant_flags(*flags,std::forward<Known>(known));
}
// Only preserve actual native scripted/timed roots for a pure InfoPortion
// write. The ordinary Level::UpdateTasks owns every later Lua invocation.
inline std::optional<PassiveRoot> passive_task(const CGameTask& task){
    const auto count=task.GetObjectivesCount(false);
    if(!task.m_ID.c_str()||!id(task.m_ID.c_str())||!count||count>journal_rows_max||
       task.GetTaskState()!=eTaskStateInProgress||task.ActiveObjectiveIdx()>=count)return {};
    PassiveRoot result{{journal_capture::content(task.m_ID.c_str()),task.m_ReceiveTime,0},&task,task.m_ID.c_str(),task.m_priority,
        task.ActiveObjectiveIdx(),task.m_read,{}};
    const auto raw_text=[](const shared_str& value){return std::string(value.c_str()?value.c_str():"");};
    const auto copy=[](const auto& values,std::vector<std::string>& out){
        if(values.size()>64)return false;
        for(const auto& item:values){if(!item.c_str()||!item.size()||item.size()>512)return false;out.emplace_back(item.c_str());}
        return true;
    };
    result.objectives.reserve(count);
    for(unsigned n=0;n<count;++n){const auto& obj=task.Objective(static_cast<TASK_OBJECTIVE_ID>(n));
        if(obj.m_idx!=n)return {};
        PassiveObjective value{&obj,n,std::uint32_t(obj.GetTaskState()),std::uint32_t(obj.GetTaskType()),
            {obj.m_ReceiveTime,obj.m_FinishTime,obj.m_TimeToComplete,obj.m_timer_finish}};
        if(!copy(obj.OXRMP_TypedCompleteInfos(),value.source[0])||!copy(obj.OXRMP_TypedFailInfos(),value.source[1])||
           !copy(obj.OXRMP_TypedCompleteEffects(),value.source[2])||!copy(obj.OXRMP_TypedFailEffects(),value.source[3]))return {};
        for(unsigned i=0;i<4;++i){
            if(!copy(obj.OXRMP_PassiveScriptNames(i),value.source[4+i]))return {};
            value.counts[i]=obj.OXRMP_PassiveFunctorCount(i);value.storage[i]=obj.OXRMP_PassiveFunctorStorage(i);
            if(value.counts[i]>64||(value.counts[i]&&!value.storage[i]))return {};
        }
        value.marker=obj.m_linked_map_location;value.map_object=obj.m_map_object_id;value.marker_enabled=obj.m_def_location_enabled;
        value.presentation={raw_text(obj.m_Title),raw_text(obj.m_Description),raw_text(obj.m_article_id),raw_text(obj.m_article_key),raw_text(obj.m_icon_texture_name),raw_text(obj.m_map_hint),raw_text(obj.m_map_location)};
        for(const auto& text:value.presentation)if(text.size()>1024)return {};
        // Stock SGameTaskObjective can have an uninitialized icon rectangle
        // until XML/load/set_icon_name. Do not read it for passive native
        // tasks; the actual icon name and full canonical rows are retained.
        result.objectives.push_back(std::move(value));
    }
    return result;
}
// Metadata of the actual existing/just granted native task, not just its XML.
// A Lua-created or modified task must never inherit an XML proof by matching id.
inline bool loaded_map_fields(const CGameTask& task,const TaskXml& x,const std::optional<TaskMap>& map,bool settled){
    if(!map_source_matches(x.map,map))return false;
    if(!map)return !task.m_map_location.size()&&!task.m_linked_map_location;
    if(task.m_def_location_enabled!=map->source.default_enabled||
       std::string_view(task.m_map_hint.c_str()?task.m_map_hint.c_str():"")!=std::string_view(map->source.hint))return false;
    if(settled)return !task.m_map_location.size()&&!task.m_linked_map_location&&task.m_map_object_id==UINT16_MAX;
    return same_text(task.m_map_location.c_str(),map->source.type)&&task.m_map_object_id==map->object&&
        static_cast<const void*>(task.m_linked_map_location)==map->marker;
}
inline bool loaded_task(const CGameTask& task,const TaskXml& x,const std::optional<TaskMap>& map={},bool settled=false){
    if(task.m_ID!=x.task.c_str()||task.GetObjectivesCount(false)!=1||task.m_priority!=x.priority||!same_text(task.m_Title.c_str(),x.title)||
       !same_text(task.m_Description.c_str(),x.text)||task.OXRMP_TypedOpaqueSideEffects()||task.m_article_id.size()||!loaded_icon(task,x.icon)||!loaded_map_fields(task,x,map,settled)||
       task.m_ReceiveTime!=task.m_TimeToComplete||task.m_timer_finish!=task.m_ReceiveTime)return false;
    const auto flags=loaded_flags(task);return flags&&flags->complete_info==x.complete_info&&flags->fail_info==x.fail_info&&flags->completion.additional==x.complete_additional&&flags->failure.additional==x.fail_additional&&flags->signals==x.signals;
}
}
