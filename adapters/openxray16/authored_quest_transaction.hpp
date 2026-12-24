#pragma once
#include "resident_inventory.hpp"
#include "stock_quest_witness.hpp"
#include <utility>

namespace oxrmp::authored_quest {
// No retail execution provider. A registered independent CActor with native
// inventory and callback-free authored task commit are both still required.
// A pending resident, CSE or detached fixture cannot satisfy that contract.
inline constexpr bool retail_provider_available()noexcept{return false;}
namespace research {
// Host-authored research rule only. Do not select any retail quest by ID,
// execute scripts, or infer personal reward from the canonical task phase.
inline constexpr char task_id[]="oxrmp_authored_medkit_exchange";
struct MemberClaim {
    resident::Link link;
    personal::Binding binding;
};
inline bool same_scope(const resident_inventory::Scope& a,const resident_inventory::Scope& b){
    return a.target.game==b.target.game&&a.target.protocol==b.target.protocol&&
        a.target.adapter==b.target.adapter&&a.target.manifest==b.target.manifest&&
        a.campaign==b.campaign&&a.session==b.session&&a.world==b.world;
}
// All allocation and selection happens before any debit. The actual engine's
// currently published complete journal and exact actor-0 native task instance
// must agree. Independent private inventory owns payment/reward, not actor 0.
// No extra quest registry or local phase model is stored here.
class TurnIn final {
    using Scope=resident_inventory::Scope;
    using Payment=resident_inventory::QuestPayment;
    stock_quest::View before_;
    JournalPtr published_;
    Scope scope_;
    stock_quest::Caller caller_;
    MemberClaim claim_;
    Payment payment_;
    const void* root_{};
    bool used_=false;
    TurnIn(stock_quest::View before,JournalPtr published,Scope scope,stock_quest::Caller caller,MemberClaim claim,
        Payment payment,const void* root):before_(std::move(before)),published_(std::move(published)),scope_(std::move(scope)),
        caller_(caller),claim_(std::move(claim)),payment_(payment),root_(root){}
    bool same_view(const stock_quest::View& live)const{
        return live.valid()&&live.context==before_.context&&live.roots==before_.roots&&live.book.rows==before_.book.rows;
    }
public:
    TurnIn(const TurnIn&)=delete;TurnIn& operator=(const TurnIn&)=delete;
    TurnIn(TurnIn&& other)noexcept:before_(std::move(other.before_)),published_(std::move(other.published_)),scope_(std::move(other.scope_)),
        caller_(other.caller_),claim_(std::move(other.claim_)),payment_(other.payment_),root_(other.root_),used_(other.used_){other.used_=true;}
    TurnIn& operator=(TurnIn&&)=delete;
    // Only host-selected rule/context. Caller is the accepted, one-use native
    // interaction claim; its transport nonce must already have been consumed
    // by the owner admitting the interaction, NOT by this research adapter.
    static std::optional<TurnIn> prepare(const stock_quest::View& before,const JournalPtr& published,
        const Scope& scope,const stock_quest::Caller& caller,const MemberClaim& claim,const Payment& payment) {
        if(!before.valid()||!published||published->omitted||published->rows!=before.book.rows||
            published->epoch!=before.context.generation||!published->revision||payment.revision!=published->revision||
            !caller.valid()||caller.peer<=1||caller.peer!=claim.link.id||!claim.link.socket.alive()||
            caller.choice.generation!=before.context.generation||caller.choice.level!=before.context.level||
            payment.sequence!=caller.choice.sequence||payment.objective||payment.key.occurrence||!payment.key.received||
            payment.key.task!=journal_capture::content(task_id)||!scope.session||scope.world!=before.context.generation||
            scope.campaign!=claim.binding.campaign()||scope.target.manifest!=claim.binding.manifest()||
            !party_profile::is_campaign(scope.target)||campaign_level_id(scope.target.adapter)!=before.context.level)return {};
        const auto label=scope.target.manifest.rfind(':');
        if(label==std::string::npos||party_profile::manifest(before.context.world,scope.target.manifest.substr(label+1))!=scope.target.manifest)return {};
        const auto root=before.roots.find(payment.key);if(root==before.roots.end())return {};
        unsigned matches=0;
        for(const auto& row:before.book.rows)if(row.key.task==payment.key.task){
            // Exactly one authored root-only active grant, never a repeated,
            // multi-objective, completed or other-owner task.
            if(row.key!=payment.key||row.objective||row.phase!=QuestPhase::active)return {};
            ++matches;
        }
        if(matches!=1)return {};
        return TurnIn(before,published,scope,caller,claim,payment,root->second);
    }
    // FIXTURE ONLY. A future real provider must own exact native participant
    // and item custody before implementing this protocol; the detached Book
    // and fixture Stage do not qualify. All callbacks are synchronously
    // read-only host code. `finish` is not a callable stock/Lua script; it must
    // publish a previously prepared canonical root state without any possible
    // failure, allocation, callbacks or IO. In particular do NOT call stock
    // SetTaskState here: it invokes global actor callbacks and map/time logic.
    template<class Book,class ReadView,class ReadPublished,class Witness,class Stage>
    std::optional<typename Book::QuestReceipt> commit_fixture(Book& book,const typename Book::Member& member,
       const typename Book::Carry& carried,ReadView&& read_view,ReadPublished&& read_published,
       Witness&& witness,Stage& stage) {
        static_assert(noexcept(stage.current(root_))&&noexcept(stage.finish()));
        static_assert(std::is_nothrow_move_constructible_v<stock_quest::View>&&
            std::is_nothrow_move_constructible_v<Scope>&&std::is_nothrow_move_constructible_v<MemberClaim>);
        static_assert(std::is_nothrow_move_constructible_v<typename Book::QuestReceipt>);
        if(used_)return {};
        used_=true;
        if(member.peer()!=caller_.peer||carried.kind()!=personal::Kind::medkit)return {};
        // Book's pre-commit staging can allocate. All exceptions before its
        // documented no-throw mutation point are denials; never catch/convert
        // a post-payment failure into a misleading rejected interaction.
        auto exchange=[&]()->std::optional<typename Book::QuestReceipt>{
            try{
                return book.exchange_medkit_for_antirad(member,carried,payment_,[&](const Scope& s,const resident::Link& link,
                    const personal::Binding& binding,const Payment& payment){
                    if(!same_scope(scope_,s)||link.id!=claim_.link.id||!link.socket.alive()||!claim_.link.socket.same(link.socket)||
                        !resident_inventory::same(binding,claim_.binding)||payment.key!=payment_.key||payment.objective!=payment_.objective||
                        payment.revision!=payment_.revision||payment.sequence!=payment_.sequence||!witness(s,link,binding,payment))return false;
                    auto live=read_view();
                    return read_published()==published_&&live&&same_view(*live)&&stage.current(root_);
                });
            }catch(...){return {};}
        };
        auto receipt=exchange();
        if(!receipt)return {};
        // No post-payment validation or fallible work. The exact old CSE has
        // been retired and reward staged in the same private owner's row; the
        // same stock task object's prepared state can now be published.
        stage.finish();
        return receipt;
    }
};
}
}
