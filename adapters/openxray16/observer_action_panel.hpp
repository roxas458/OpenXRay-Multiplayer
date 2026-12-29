#pragma once
#include "oxrmp/observer_action.hpp"
#include <array>
#include <chrono>
#include <optional>
#include <string>
#include <vector>
#include <utility>

namespace oxrmp::static_surface {
enum class PairingPhase {disabled,unpaired,requested,paired,revoked};
struct ActionView {
    PairingPhase phase=PairingPhase::disabled;
    std::optional<observer_action::Receipt> receipt;
};
// No optimistic inventory or quest events. This panel has no engine game
// state and owns only local key edges, pending status and an exact host receipt.
class ActionPanel final {
public:
    using Clock=std::chrono::steady_clock;
    enum Key {pair,nearby,inventory,drop,pickup};
    struct Intent{Key key;std::uint64_t grant;};
private:
    ActionView view_;
    std::array<bool,5> pressed_{};
    std::optional<Intent> queued_;
    std::optional<observer_action::Kind> waiting_;
    std::uint32_t before_{};
    Clock::time_point deadline_{};
    bool timed_out_=false,send_failed_=false,pair_failed_=false,inventory_blocked_=false;
public:
    void clear(){*this=ActionPanel{};}
    void lose_focus(){pressed_.fill(false);queued_.reset();}
    void key(Key key,bool down,std::uint64_t current_grant){
        const auto i=std::size_t(key);if(!down){pressed_[i]=false;return;}
        if(pressed_[i])return;
        pressed_[i]=true;
        if(!queued_&&current_grant&&view_.phase!=PairingPhase::disabled)
            queued_=Intent{key,current_grant};
    }
    std::optional<Key> take(std::uint64_t grant){
        auto next=queued_;queued_.reset();
        if(!next||next->grant!=grant)return{};
        return next->key;
    }
    void update(ActionView current,Clock::time_point now){
        view_=std::move(current);
        if(view_.receipt){
            const auto& r=*view_.receipt;
            if(!r.sequence||!observer_action::valid(r.kind,{r.result,r.medkits,r.inventory_known}))view_.receipt.reset();
        }
        if(view_.phase!=PairingPhase::paired){
            waiting_.reset();before_=0;timed_out_=send_failed_=inventory_blocked_=false;
            view_.receipt.reset();
            if(view_.phase==PairingPhase::requested||view_.phase==PairingPhase::revoked||view_.phase==PairingPhase::disabled)pair_failed_=false;
            if(view_.phase==PairingPhase::disabled||view_.phase==PairingPhase::revoked)queued_.reset();
            return;
        }
        pair_failed_=false;
        if(waiting_){
            if(view_.receipt&&view_.receipt->sequence>before_&&view_.receipt->kind==*waiting_){
                waiting_.reset();timed_out_=send_failed_=inventory_blocked_=false;
            }else if(now>=deadline_)timed_out_=true;
        }
    }
    bool can_pair()const{return view_.phase==PairingPhase::unpaired;}
    bool can_submit()const{return view_.phase==PairingPhase::paired&&!waiting_;}
    bool inventory_allows(observer_action::Kind kind)const{
        using observer_action::Kind;
        if(kind!=Kind::drop_medkit&&kind!=Kind::pickup_medkit)return true;
        const auto& r=view_.receipt;
        return r&&r->inventory_known&&r->medkits==(kind==Kind::drop_medkit?1:0)&&
            !waiting_&&!send_failed_;
    }
    void inventory_unavailable(){inventory_blocked_=true;}
    void pairing_attempt(bool submitted){pair_failed_=!submitted;}
    void action_attempt(observer_action::Kind kind,bool submitted,Clock::time_point now){
        if(!can_submit())return;
        send_failed_=!submitted;inventory_blocked_=false;
        if(!submitted)return;
        waiting_=kind;before_=view_.receipt?view_.receipt->sequence:0;
        deadline_=now+std::chrono::seconds(5);timed_out_=false;
    }
    // Status text is enum-derived and bounded; no untrusted names/text or
    // locally inferred counts. Inventory is explicitly the last host result.
    std::vector<std::string> lines(bool ru,bool read_only=false)const{
        using observer_action::Result;
        const auto tr=[ru](const char* en,const auto* rus){return ru?reinterpret_cast<const char*>(rus):en;};
        if(view_.phase==PairingPhase::disabled)return {};
        std::vector<std::string> out{read_only?tr("PERSONAL INVENTORY (READ-ONLY)",u8"ЛИЧНЫЙ ИНВЕНТАРЬ (ПРОСМОТР)"):
            tr("PRIVATE ACTIONS (TEST)",u8"ЛИЧНЫЕ ДЕЙСТВИЯ (ТЕСТ)")};
        if(view_.phase==PairingPhase::revoked){
            out.emplace_back(tr("Pairing unavailable or lost. Reconnect.",u8"Привязка не подтверждена или потеряна. Переподключись."));return out;
        }
        if(view_.phase!=PairingPhase::paired){
            if(pair_failed_)out.emplace_back(tr("Pairing unavailable. Check private setup; P: retry.",u8"Привязка недоступна. Проверь профиль; P: повторить."));
            else if(view_.phase==PairingPhase::requested)out.emplace_back(tr("Pairing requested. Awaiting host.",u8"Запрос привязки. Ожидаем хост."));
            else out.emplace_back(tr("P: request local profile pairing",u8"P: привязать локальный профиль"));
            return out;
        }
        if(read_only)out.emplace_back(tr("I: refresh actual personal medkit count",u8"I: проверить личные аптечки"));
        else{
            out.emplace_back(tr("E: nearby action   I: inventory",u8"E: взаимодействие   I: инвентарь"));
            out.emplace_back(tr("G: drop private medkit   F: pick up",u8"G: выброс личной аптечки   F: подобрать"));
        }
        if(waiting_){
            out.emplace_back(timed_out_?tr("No host result. Reconnect before retry.",u8"Нет ответа. Переподключись перед повтором."):
                tr("Awaiting host result...",u8"Ожидаем ответ хоста..."));
            return out;
        }
        if(inventory_blocked_)out.emplace_back(tr("I: refresh count; last result does not allow this.",u8"I: обнови число; текущий ответ не позволяет действие."));
        if(send_failed_)out.emplace_back(tr("Request not sent.",u8"Запрос не отправлен."));
        if(view_.receipt&&!send_failed_&&(!read_only||view_.receipt->kind==observer_action::Kind::inspect)){
            const auto& r=*view_.receipt;
            const char* text=nullptr;
            switch(r.result){
            case Result::denied:text=tr("Host declined the request.",u8"Хост отклонил запрос.");break;
            case Result::no_target:text=tr("No permitted nearby target.",u8"Нет подходящей цели рядом.");break;
            case Result::inspected:text=r.kind==observer_action::Kind::inspect?tr("Private inventory checked.",u8"Личный инвентарь проверен."):
                tr("Nearby target inspected.",u8"Цель рядом осмотрена.");break;
            case Result::talk_requested:text=tr("Talk requested. Host confirmation needed.",u8"Запрос диалога. Нужно подтверждение хоста.");break;
            case Result::dropped:text=tr("Host confirmed private medkit drop.",u8"Хост подтвердил выброс личной аптечки.");break;
            case Result::picked_up:text=tr("Host confirmed private medkit pickup.",u8"Хост подтвердил подбор личной аптечки.");break;
            case Result::host_too_far:text=tr("Host is too far for this action.",u8"Хост слишком далеко для действия.");break;
            case Result::busy:text=tr("Host is busy. Try a new request later.",u8"Хост занят. Повтори позже.");break;
            }
            if(text)out.emplace_back(text);
            if(r.inventory_known&&observer_action::valid(r.kind,{r.result,r.medkits,r.inventory_known})){
                out.emplace_back(std::string(tr("Private medkits (last host result): ",u8"Личные аптечки (ответ хоста): "))+std::to_string(r.medkits));
                return out;
            }
        }
        out.emplace_back(tr("Private inventory: not confirmed",u8"Личный инвентарь: нет подтверждения"));
        return out;
    }
};
}
