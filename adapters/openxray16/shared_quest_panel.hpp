#pragma once
#include "journal_view.hpp"
#include "oxrmp/snapshot_slot.hpp"
namespace oxrmp::shared_quest_panel {
// UI thread writes a projection of exactly the immutable book already exposed
// to the PDA, after the load barrier. Renderer never touches the live endpoint
// or a stock task. Do not retain an old future while waiting for a new epoch.
using Lines=std::vector<std::string>;
class View {
    bool enabled_=false,ru_=false;
    JournalPtr book_;
    SnapshotSlot<Lines> lines_;
public:
    void clear(){
        if(!enabled_)return;
        enabled_=false;book_.reset();lines_.store({});
    }
    void update(bool shared,const JournalPtr& b,bool ru){
        if(!shared){clear();return;}
        if(enabled_&&book_==b&&ru_==ru)return;
        enabled_=true;book_=b;ru_=ru;
        Lines lines;
        if(!b||!(b->epoch&1u)||!b->revision){
            lines.emplace_back(journal_view::tr(ru,"Party quests: waiting for host journal",u8"Общие задания: ожидание журнала хоста"));
        }else{
            unsigned active=0,done=0,failed=0;
            for(const auto& row:b->rows)if(!row.objective){
                switch(row.phase){
                case QuestPhase::active:++active;break;
                case QuestPhase::completed:++done;break;
                case QuestPhase::failed:++failed;break;
                }
            }
            lines.push_back(std::string(journal_view::tr(ru,"Party quests: active ",u8"Задания: активны "))+std::to_string(active)+
                (journal_view::tr(ru," | done ",u8" | выполнены "))+std::to_string(done)+
                (journal_view::tr(ru," | failed ",u8" | провалены "))+std::to_string(failed));
            if(b->omitted)lines.push_back(std::string(journal_view::tr(ru,"Tasks omitted: ",u8"Не показано заданий: "))+std::to_string(b->omitted));
            lines.emplace_back(journal_view::tr(ru,"Alt+J: party journal",u8"Alt+J: общий журнал"));
        }
        lines_.store(std::make_shared<const Lines>(std::move(lines)));
    }
    std::shared_ptr<const Lines> lines()const{return lines_.load();}
};
inline View& local(){static View v;return v;}
}
