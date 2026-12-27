#pragma once
#include <cstdint>
class CGameTask;
class CGameTaskManager;
namespace oxrmp::stock_task_party {
// No Lua can create this scope. The native stock GameTaskManager enters it
// only around the untouched UpdateState call, never around callbacks/awards.
class Scope final {
    static inline thread_local const Scope* current_{};
    const Scope* previous_; // restore nesting exactly; nested scope denied
public:
    CGameTaskManager* const manager;
    CGameTask* const task;
    const std::uint32_t objective;
    Scope(CGameTaskManager* m,CGameTask* t,std::uint32_t i)noexcept:previous_(current_),manager(m),task(t),objective(i){current_=this;}
    ~Scope(){current_=previous_;}
    Scope(const Scope&)=delete;Scope& operator=(const Scope&)=delete;
    static const Scope* current()noexcept{return current_&&!current_->previous_&&current_->objective==0?current_:nullptr;}
};
}
