#pragma once
#include <cstdint>
#include <optional>
#include <string_view>

namespace oxrmp::typed_stock_quest::marker {
// This transient scope is used only around the original host TransferInfo
// of a fully proven map grant. The stock CGameTask::Load consumes exactly
// one matching original task+story enum resolution. Ordinary stock loads
// do not enter this scope and retain their original Lua lookup unchanged.
class GrantLookup {
    static inline thread_local GrantLookup* current_=nullptr;
    std::string_view task_,symbol_;std::uint32_t story_{};
    bool entered_{},claimed_{},clean_=true;
public:
    GrantLookup(std::string_view task,std::string_view symbol,std::uint32_t story)noexcept:task_(task),symbol_(symbol),story_(story){
        if(current_){current_->clean_=false;return;}
        if(task.empty()||symbol.empty()||story==UINT32_MAX)return;
        current_=this;entered_=true;
    }
    ~GrantLookup(){if(entered_)current_=nullptr;}
    GrantLookup(const GrantLookup&)=delete;GrantLookup& operator=(const GrantLookup&)=delete;
    bool entered()const noexcept{return entered_&&clean_;}
    bool accepted()const noexcept{return entered_&&claimed_&&clean_;}
    static std::optional<std::uint32_t> resolve(const char* task,const char* symbol)noexcept{
        if(!current_)return {};
        // Never fall back to Lua on a second/mismatched construction while
        // the one exact native effect is in progress. Stock sees no map
        // target, and the typed postcondition freezes campaign recovery.
        if(!task||!symbol||current_->claimed_||!current_->clean_||std::string_view(task)!=current_->task_||std::string_view(symbol)!=current_->symbol_){
            current_->clean_=false;return UINT32_MAX;
        }
        current_->claimed_=true;return current_->story_;
    }
};
}
