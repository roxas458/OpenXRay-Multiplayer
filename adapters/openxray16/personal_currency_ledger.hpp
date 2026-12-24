#pragma once
#include "live_inventory_capture.hpp"
#include <memory>
#include <thread>
namespace oxrmp::personal_currency {
// Host-authored exact stock action classification. NPC debit/credit still
// requires separate canonical NPC native owner/amount/quest evidence. Never
// infer a currency grant or direction from a guest-supplied amount.
enum class Kind{npc_debit,npc_credit,mint_credit};
struct Change{Kind kind;std::uint32_t amount{};};
inline bool operator==(Change a,Change b)noexcept{return a.kind==b.kind&&a.amount==b.amount;}
struct Amounts{std::uint32_t before{},after{};};
inline bool operator==(Amounts a,Amounts b)noexcept{return a.before==b.before&&a.after==b.after;}
inline std::optional<Amounts> plan(std::optional<std::uint32_t> current,Change change)noexcept{
    if(!current||!change.amount)return {};
    switch(change.kind){
    case Kind::npc_debit:if(change.amount>*current)return {};return Amounts{*current,*current-change.amount};
    case Kind::npc_credit:case Kind::mint_credit:
        if(change.amount>UINT32_MAX-*current)return {};
        return Amounts{*current,*current+change.amount};
    }
    return {};
}
struct Context {
    std::uint64_t task{};std::uint32_t objective{},revision{};std::uint64_t sequence{};
    std::uint16_t npc=UINT16_MAX;lifetime::Mark npc_birth;
};
inline bool valid(const Context& c)noexcept{return c.task&&c.revision&&c.sequence&&c.npc&&c.npc!=UINT16_MAX&&c.npc_birth.alive();}
inline bool same(const Context& a,const Context& b)noexcept{
    return a.task==b.task&&a.objective==b.objective&&a.revision==b.revision&&a.sequence==b.sequence&&a.npc==b.npc&&a.npc_birth.same(b.npc_birth);
}
// Actual native owner wrapper must supply these two exact host fields from
// the same independently admitted actor/CSE and keep their lifetime/freeze.
// This primitive never sends GE_MONEY, calls set_money(), or accesses actor0.
class BalanceFields final{
    enum class Phase{prepared,committed,reverted};Phase phase_=Phase::prepared;
    std::uint32_t& local_;std::uint32_t& server_;const Amounts amounts_;
    std::uint32_t* npc_local_{};std::uint32_t* npc_server_{};const std::optional<Amounts> counterparty_;
    lifetime::Owner life_;
    BalanceFields(std::uint32_t& local,std::uint32_t& server,Amounts a,std::uint32_t* npc_local=nullptr,std::uint32_t* npc_server=nullptr,std::optional<Amounts> npc={})
        :local_(local),server_(server),amounts_(a),npc_local_(npc_local),npc_server_(npc_server),counterparty_(npc){}
    bool values(bool after)const noexcept{
        const auto expected=after?amounts_.after:amounts_.before;
        if(local_!=expected||server_!=expected)return false;
        if(counterparty_){const auto n=after?counterparty_->after:counterparty_->before;return *npc_local_==n&&*npc_server_==n;}
        return true;
    }
    void write(bool after)noexcept{
        local_=server_=after?amounts_.after:amounts_.before;
        if(counterparty_)*npc_local_=*npc_server_=after?counterparty_->after:counterparty_->before;
    }
public:
    BalanceFields(const BalanceFields&)=delete;BalanceFields& operator=(const BalanceFields&)=delete;
    static std::unique_ptr<BalanceFields> prepare(std::uint32_t& local,std::uint32_t& server,Amounts a)noexcept{
        try{if(&local==&server||a.before==a.after||local!=a.before||server!=a.before)return {};
            return std::unique_ptr<BalanceFields>(new BalanceFields(local,server,a));}catch(...){return {};}
    }
    // A transfer is conserved across two independently mirrored local/native
    // server money owners. No clamping, mint fallback or partial field write.
    static std::unique_ptr<BalanceFields> prepare_pair(std::uint32_t& local,std::uint32_t& server,Amounts a,
        std::uint32_t& npc_local,std::uint32_t& npc_server,Change change)noexcept{
        try{
            if(change.kind==Kind::mint_credit||!(plan(a.before,change)==std::optional<Amounts>(a))||
                &local==&server||&npc_local==&npc_server||&local==&npc_local||&local==&npc_server||&server==&npc_local||&server==&npc_server||
                local!=a.before||server!=a.before||npc_local!=npc_server)return {};
            const auto inverse=change.kind==Kind::npc_debit?Kind::npc_credit:Kind::npc_debit;
            const auto b=plan(npc_local,{inverse,change.amount});if(!b)return {};
            return std::unique_ptr<BalanceFields>(new BalanceFields(local,server,a,&npc_local,&npc_server,b));
        }catch(...){return {};}
    }
    bool matches(Amounts a,Change change)const noexcept{
        if(!(amounts_==a)||!(plan(a.before,change)==std::optional<Amounts>(a)))return false;
        if(change.kind==Kind::mint_credit)return !counterparty_;
        if(!counterparty_)return false;
        const auto inverse=change.kind==Kind::npc_debit?Kind::npc_credit:Kind::npc_debit;
        return plan(counterparty_->before,{inverse,change.amount})==counterparty_;
    }
    const std::optional<Amounts>& counterparty()const noexcept{return counterparty_;}
    lifetime::Mark lifetime()const noexcept{return life_.mark();}
    bool before()const noexcept{return phase_==Phase::prepared&&values(false);}
    bool after()const noexcept{return phase_==Phase::committed&&values(true);}
    bool commit()noexcept{if(!before())return false;write(true);phase_=Phase::committed;return true;}
    bool rollback()noexcept{if(!after())return false;write(false);phase_=Phase::reverted;return true;}
};
// One exact actual guest role and its durable known prior balance. No item
// bag duplication or Store write here: a successful balance is one field of
// the SAME full native member capture used by the checkpoint Gate. No alive
// active owner currently installs this ledger.
class Ledger final{
    using Scope=guest_story::Scope;
public:
    using RestoredWitness=std::function<bool(const Scope&,const live_inventory::Source&)>;
    using Witness=std::function<bool(const Scope&,const Context&,const Change&)>;
    class Ticket final{
        friend class Ledger;const Ledger* ledger_{};lifetime::Mark mark_;Context context_;
        Ticket(const Ledger* ledger,lifetime::Mark mark,Context c):ledger_(ledger),mark_(mark),context_(std::move(c)){}
    };
    class Receipt final{
        friend class Ledger;const Ledger* ledger_{};lifetime::Mark mark_;Context context_;Change change_;Amounts amounts_;lifetime::Mark fields_;std::optional<Amounts> counterparty_;
        Receipt(const Ledger* ledger,lifetime::Mark mark,Context c,Change change,Amounts a,const BalanceFields& fields)
            :ledger_(ledger),mark_(mark),context_(std::move(c)),change_(change),amounts_(a),fields_(fields.lifetime()),counterparty_(fields.counterparty()){}
    public:
        bool same(const Context& c,Change change,Amounts a)const noexcept{return mark_.alive()&&fields_.alive()&&personal_currency::same(context_,c)&&change_==change&&amounts_==a;}
        std::optional<Amounts> counterparty()const noexcept{return same(context_,change_,amounts_)?counterparty_:std::nullopt;}
    };
private:
    enum class Phase{idle,prepared,host_committed,fenced};Phase phase_=Phase::idle;
    struct Pending{Context context;Change change;Amounts amounts;lifetime::Owner token;lifetime::Mark fields;};
    const Scope scope_;const live_inventory::Source source_;std::uint32_t balance_{};
    const std::thread::id thread_=std::this_thread::get_id();std::uint64_t last_{};bool busy_{};std::optional<Pending> pending_;
    struct Busy{bool& flag;explicit Busy(bool& f):flag(f){flag=true;}~Busy(){flag=false;}};
    Ledger(Scope s,live_inventory::Source source):scope_(std::move(s)),source_(std::move(source)),balance_(*source_.state.money){}
    bool owner()const noexcept{return thread_==std::this_thread::get_id();}
    bool current(const Scope& s)const{return owner()&&live_inventory::host(s)&&live_inventory::same_scope(scope_,s);}
    bool ticket(const Ticket& t)const noexcept{return owner()&&pending_&&t.ledger_==this&&t.mark_.alive()&&t.mark_.same(pending_->token.mark())&&same(t.context_,pending_->context);}
    bool allowed(const Scope& s,const Witness& w)const{return pending_&&valid(pending_->context)&&current(s)&&w&&w(s,pending_->context,pending_->change)&&current(s)&&valid(pending_->context);}
    void finish_stage(Phase next)noexcept{if(pending_)pending_->token.retire();pending_.reset();phase_=next;}
public:
    Ledger(const Ledger&)=delete;Ledger& operator=(const Ledger&)=delete;
    static std::unique_ptr<Ledger> restore(const Scope& s,const live_inventory::Source& source,const personal::State& audited,const RestoredWitness& witness)noexcept{
        try{if(!source.state.money||!live_inventory::exact_restored(source,s,audited)||!witness||!witness(s,source)||!live_inventory::source_for(source,s))return {};
            return std::unique_ptr<Ledger>(new Ledger(s,source));}catch(...){return {};}
    }
    std::optional<Ticket> prepare(const Scope& s,Context c,Change change,const Witness& frozen_metadata)noexcept{
        if(!owner()||busy_||phase_!=Phase::idle||!c.sequence||c.sequence<=last_)return {};
        last_=c.sequence; // consumed even if a stale/insufficient request
        try{
            Busy hold(busy_);if(!current(s)||!valid(c)||!frozen_metadata||!frozen_metadata(s,c,change)||!current(s)||!valid(c))return {};
            const auto a=plan(balance_,change);if(!a)return {};
            pending_.emplace(Pending{std::move(c),change,*a,lifetime::Owner{},lifetime::Mark{}});phase_=Phase::prepared;
            return Ticket(this,pending_->token.mark(),pending_->context);
        }catch(...){finish_stage(Phase::fenced);return {};}
    }
    bool cancel_before_write(const Ticket& t,const Scope& s,const Witness& unchanged)noexcept{
        if(busy_||phase_!=Phase::prepared||!ticket(t))return false;
        try{Busy hold(busy_);if(!allowed(s,unchanged)){finish_stage(Phase::fenced);return false;}finish_stage(Phase::idle);return true;}
        catch(...){finish_stage(Phase::fenced);return false;}
    }
    std::optional<Amounts> amounts(const Ticket& t)const noexcept{return ticket(t)&&phase_==Phase::prepared?std::optional<Amounts>(pending_->amounts):std::nullopt;}
    std::optional<Receipt> commit(const Ticket& t,const Scope& s,BalanceFields& fields,const Witness& frozen_metadata)noexcept{
        if(busy_||phase_!=Phase::prepared||!ticket(t))return {};
        try{
            Busy hold(busy_);if(!allowed(s,frozen_metadata)||!fields.matches(pending_->amounts,pending_->change)||!fields.before())return {};
            Receipt proof(this,t.mark_,pending_->context,pending_->change,pending_->amounts,fields); // all receipt state before native mutation
            if(!fields.commit())return {};
            pending_->fields=fields.lifetime();phase_=Phase::host_committed;return proof;
        }catch(...){finish_stage(Phase::fenced);return {};}
    }
    // Host-native balance commit alone is NOT an award or a checkpoint.
    // The exact canonical quest/NPC transaction and actual remote native
    // apply must independently confirm this receipt before the ledger opens.
    bool finish(const Ticket& t,const Receipt& r,const Scope& s,BalanceFields& fields,const Witness& canonical,const Witness& replica)noexcept{
        if(busy_||phase_!=Phase::host_committed||!ticket(t)||r.ledger_!=this||!r.mark_.same(t.mark_)||!r.fields_.same(fields.lifetime())||!pending_->fields.same(fields.lifetime())||!r.same(pending_->context,pending_->change,pending_->amounts))return false;
        try{
            Busy hold(busy_);if(!current(s)||!fields.matches(pending_->amounts,pending_->change)||!fields.after()){finish_stage(Phase::fenced);return false;}
            if(!allowed(s,canonical)||!allowed(s,replica))return false;
            if(!fields.after()){finish_stage(Phase::fenced);return false;}
            balance_=pending_->amounts.after;finish_stage(Phase::idle);return true;
        }catch(...){finish_stage(Phase::fenced);return false;}
    }
    // Explicit no-other-commit witness (canonical action, independent NPC
    // change beyond this paired payment and remote have NOT applied). Only then undo exact fields. Once any host write is attempted,
    // failure fences this owner for verified common checkpoint recovery.
    bool fail(const Ticket& t,const Scope& s,BalanceFields& fields,const Witness& no_other_commit)noexcept{
        if(busy_||!ticket(t))return false;
        try{Busy hold(busy_);
            if(phase_==Phase::prepared){const bool unchanged=allowed(s,no_other_commit)&&fields.matches(pending_->amounts,pending_->change)&&fields.before();finish_stage(unchanged?Phase::idle:Phase::fenced);return unchanged;}
            const bool restored=phase_==Phase::host_committed&&pending_->fields.same(fields.lifetime())&&allowed(s,no_other_commit)&&fields.matches(pending_->amounts,pending_->change)&&fields.rollback();
            finish_stage(Phase::fenced);return restored;
        }catch(...){finish_stage(Phase::fenced);return false;}
    }
    std::optional<std::uint32_t> checkpoint_balance(const Scope& s,const personal::State& audited)const noexcept{
        try{if(busy_||phase_!=Phase::idle||!current(s)||!personal::valid(audited)||audited.money!=balance_)return {};return balance_;}catch(...){return {};}
    }
};
}
