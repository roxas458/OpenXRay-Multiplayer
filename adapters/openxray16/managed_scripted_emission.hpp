#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
namespace oxrmp::managed_scripted_emission {
// Local authored-script call only. No wire data, actor selection, client HP,
// guessed WFX timing, radius or damage derived from the story actor.
enum class Result:int {recovery=-2,unavailable=-1,sheltered=0,applied=1};
// Transport gates can rotate even when the real stock scene and ALife
// state did not reload. Keep them in the source receipt, but never let a
// socket or ground generation rotation reset the canonical pulse history.
struct World {
    std::uint64_t epoch{},level{};std::uint32_t generation{};std::uint64_t scene{},load{};
    bool operator==(const World& b)const noexcept{return epoch==b.epoch&&level==b.level&&generation==b.generation&&scene==b.scene&&load==b.load;}
    bool valid()const noexcept{return epoch&&level&&generation&&scene&&load;}
    bool same_history(const World& b)const noexcept{return level==b.level&&scene==b.scene&&load==b.load;}
    bool newer_history(const World& b)const noexcept{return scene>=b.scene&&load>=b.load&&(scene>b.scene||load>b.load);}
    bool transport_current(const World& b)const noexcept{return epoch>b.epoch||(epoch==b.epoch&&generation>=b.generation);}
};
// Only the actual successful stock save-load/new-game completion hooks call
// native_load_completed. No save writer, online fence or guest reconnect.
inline std::atomic<std::uint64_t>& load_sequence(){static std::atomic<std::uint64_t> value{0};return value;}
inline void native_load_completed()noexcept{
    auto& serial=load_sequence();auto n=serial.load(std::memory_order_relaxed);
    while(n!=UINT64_MAX&&!serial.compare_exchange_weak(n,n+1,std::memory_order_release,std::memory_order_relaxed)){}
}
inline std::uint64_t native_load_serial()noexcept{const auto n=load_sequence().load(std::memory_order_acquire);return n==UINT64_MAX?0:n;}
enum class Kind:std::uint8_t {direct_health,original_telepatic,original_first_wave,cop_repeat,cop_final};
struct Pulse {
    World world;std::uint32_t serial{};std::uint16_t shelter{};std::string effect;float loss{};Kind kind=Kind::direct_health;std::uint64_t roster{},stock_game{};std::uint32_t wave_birth{};std::array<std::uint64_t,2> guest{};bool restored_final{};
    bool operator==(const Pulse& b)const noexcept{return world==b.world&&serial==b.serial&&shelter==b.shelter&&effect==b.effect&&loss==b.loss&&kind==b.kind&&roster==b.roster&&stock_game==b.stock_game&&wave_birth==b.wave_birth&&guest==b.guest&&restored_final==b.restored_final;}
    bool same_event(const Pulse& b)const noexcept{return world.same_history(b.world)&&serial==b.serial&&shelter==b.shelter&&effect==b.effect&&loss==b.loss&&kind==b.kind&&roster==b.roster&&stock_game==b.stock_game&&wave_birth==b.wave_birth&&guest==b.guest&&restored_final==b.restored_final;}
};
inline bool valid(const Pulse& p)noexcept{
    if(!p.world.valid()||!p.serial||p.effect.empty()||p.effect.size()>128||!std::isfinite(p.loss)||p.loss<=0.f)return false;
    if(p.restored_final&&p.kind!=Kind::cop_final)return false;
    const bool no_wave=!p.wave_birth&&p.guest==std::array<std::uint64_t,2>{};
    if(p.kind==Kind::direct_health)return p.loss<=1.f&&p.shelter&&p.shelter!=UINT16_MAX&&!p.roster&&!p.stock_game&&no_wave;
    if(p.kind==Kind::cop_repeat||p.kind==Kind::cop_final)return !p.shelter&&p.roster&&p.stock_game&&!p.wave_birth&&p.effect=="fx_surge_day_3"&&
        (p.kind==Kind::cop_final?p.loss==1.f:p.loss<=0.4f);
    if(p.shelter||!p.roster||!p.stock_game||(p.effect!="fx_blowout_day"&&p.effect!="fx_blowout_night"))return false;
    if(p.kind==Kind::original_telepatic)return p.loss<=1.f&&no_wave;
    return p.kind==Kind::original_first_wave&&p.loss==2.5f&&p.wave_birth&&p.guest!=std::array<std::uint64_t,2>{};
}
// Pure audit of the pinned stock CEntityCondition health commit. This does
// NOT write a predicted HP: the native method must execute ChangeHealth and
// the shared stock commit/clamp, then compare actual condition readback.
struct Condition {float hp{},now{},invulnerable{},kill_threshold{},last_chance{},duration{};bool harmable{},god{};};
struct Readback {float before{},after{},invulnerable{};bool cop_marked{};};
// In the pinned engine, Lua's health property is ChangeHealth(delta), not
// an absolute setter. The original surviving final branch reads binary32
// health, subtracts 0.05 in Lua number arithmetic, then narrows to float.
// Only the nonnegative setter path is admitted here: no critical/negative
// health callback or speculative death attributed to a marked survivor.
// Exact original repeat-survival clamp. The script still calls hit()
// when the clamped power is zero; it is NOT equivalent to missing cover,
// a failed source, a new shield or a new protected participant.
inline std::optional<float> cop_repeat_power(float hp,float raw,bool survived)noexcept{
    if(!std::isfinite(hp)||hp<=0.f||hp>1.f||!std::isfinite(raw)||raw<=0.f||raw>.4f)return {};
    return survived&&hp<=raw?static_cast<float>((std::max)(0.,double(hp)-.05)):raw;
}
inline bool cop_protected_zero(float hp,bool survived)noexcept{
    return survived&&std::isfinite(hp)&&hp>0.f&&static_cast<float>((std::max)(0.,double(hp)-.05))==0.f;
}
inline std::optional<float> cop_marked_delta(float hp)noexcept{
    if(!std::isfinite(hp)||hp<.05f||hp>1.f)return {};
    const auto delta=static_cast<float>(double(hp)-.05);
    if(!std::isfinite(delta)||delta<0.f||delta>1.f)return {};
    return delta;
}
inline std::optional<Readback> cop_marked_expected(float hp,float now,float invulnerable,bool god)noexcept{
    const auto delta=cop_marked_delta(hp);
    if(!delta||!std::isfinite(now)||!std::isfinite(invulnerable))return {};
    const float after=god||now<=invulnerable?hp:(std::min)(1.f,hp+*delta);
    if(!std::isfinite(after)||after<hp)return {};
    return Readback{hp,after,invulnerable,true};
}
inline std::optional<Readback> expected(const Condition& c,float loss)noexcept{
    if(!std::isfinite(loss)||loss<=0.f||loss>1.f||!std::isfinite(c.hp)||c.hp<=0.f||c.hp>1.f||
       !std::isfinite(c.now)||!std::isfinite(c.invulnerable)||!std::isfinite(c.kill_threshold)||c.kill_threshold<0.f||c.kill_threshold>1.f||
       !std::isfinite(c.last_chance)||c.last_chance<0.f||c.last_chance>c.kill_threshold||!std::isfinite(c.duration)||c.duration<0.f)return {};
    Readback out{c.hp,c.hp,c.invulnerable};
    if(!c.god&&c.now>c.invulnerable&&c.harmable){
        const float candidate=c.hp-loss;
        if(c.hp>c.kill_threshold&&candidate<0.f){out.after=c.last_chance;out.invulnerable=c.now+c.duration;}
        else out.after=(std::max)(-.01f,(std::min)(1.f,candidate)); // stock MIN_HEALTH and max_health=1
        if(!std::isfinite(out.invulnerable))return {};
    }
    return out;
}
// Canonical local high water survives an individual native row/role close.
// A duplicate exact last pulse is a read-only receipt; old or altered pulse
// ID never starts again. Only a genuinely newer stock scene or successful
// ALife load/new game permits a distinct pulse history.
class Ledger final {
    std::optional<Pulse> last_;Result result_=Result::unavailable;std::atomic<bool> busy_{false};
    std::optional<Readback> health_;
    // The failed stock-history witness is independent of the current role,
    // transport gate and writer thread. Only a genuinely new completed
    // ALife reader/new-game serial can make that uncertain history obsolete.
    std::atomic<std::uint64_t> fault_load_{0};
    friend class CopPartyLedger;
    void fault_active(std::uint64_t load)noexcept{
        if(busy()&&last_&&last_->world.load==load){
            fault_load_.store(load,std::memory_order_release);result_=Result::recovery;health_.reset();
            busy_.store(false,std::memory_order_release);
        }
    }
public:
    bool busy()const noexcept{return busy_.load(std::memory_order_acquire);}
    bool faulted_history(std::uint64_t load)const noexcept{
        const auto fault=fault_load_.load(std::memory_order_acquire);
        return fault&&(!load||load<=fault);
    }
    std::optional<Result> replay(const Pulse& p)const noexcept{
        if(!valid(p)||busy())return Result::unavailable;
        if(!last_)return {};
        if(!p.world.same_history(last_->world)){
            if(!p.world.newer_history(last_->world))return Result::unavailable;
            // A new native Level birth can precede a completed stock load.
            // It is not proof of recovery from an uncertain effect in the
            // old stock history, so a later valid pulse cannot heal the fault.
            if(faulted_history(p.world.load))return Result::recovery;
            return {};
        }
        if(result_==Result::recovery)return Result::recovery;
        if(p.serial<last_->serial)return Result::unavailable;
        if(p.serial==last_->serial)return p.same_event(*last_)?result_:Result::unavailable;
        if(!p.world.transport_current(last_->world)||p.kind!=last_->kind||
           (p.kind!=Kind::direct_health&&p.stock_game<=last_->stock_game))return Result::unavailable;
        return {};
    }
    bool begin(const Pulse& p){
        if(replay(p))return false;
        last_=p;result_=Result::unavailable;health_.reset();busy_.store(true,std::memory_order_release);return true;
    }
    bool sheltered(const Pulse& p)noexcept{
        if(!busy()||!last_||!(*last_==p))return false;
        result_=Result::sheltered;busy_.store(false,std::memory_order_release);return true;
    }
    bool applied(const Pulse& p,const Readback& hp)noexcept{
        if(!busy()||!last_||!(*last_==p)||!std::isfinite(hp.before)||hp.before<=0.f||hp.before>1.f||
           !std::isfinite(hp.after)||!std::isfinite(hp.invulnerable))return false;
        if(hp.cop_marked){
            if(p.kind!=Kind::cop_final)return false;
            const auto delta=cop_marked_delta(hp.before);if(!delta)return false;
            const auto enabled=(std::min)(1.f,hp.before+*delta);
            if(hp.after!=hp.before&&hp.after!=enabled)return false;
        }else if((p.kind==Kind::cop_final?hp.after!=-1.f:hp.after<-.01f)||hp.after>hp.before)return false;
        health_=hp;result_=Result::applied;busy_.store(false,std::memory_order_release);return true;
    }
    void fault(const Pulse& p)noexcept{
        if(last_&&*last_==p){
            // Store before releasing busy: an independent writer must see
            // the failed history even if the old transport cannot be fenced.
            fault_load_.store(p.world.load,std::memory_order_release);
            result_=Result::recovery;health_.reset();busy_.store(false,std::memory_order_release);
        }
    }
    std::optional<Readback> readback(const Pulse& p)const noexcept{return last_&&p.same_event(*last_)&&result_==Result::applied?health_:std::nullopt;}
};
inline Ledger& ledger(){static Ledger value;return value;}
inline Ledger& psychic_ledger(){static Ledger value;return value;}
// Only the authentic vanilla callback creates this group source. One
// event high-water prevents an old serial from gaining new members after
// reconnect. Each actual receipt is bound to an independent native owner.
using CopMember=std::array<std::uint64_t,2>;
inline constexpr std::size_t cop_party_limit=3;
struct CopMemberPlan {
    CopMember member{};bool sheltered{};std::uint64_t birth{},step{};std::uint32_t client{};std::uint16_t actor{};
    bool operator==(const CopMemberPlan& b)const noexcept{return member==b.member&&sheltered==b.sheltered&&birth==b.birth&&
        step==b.step&&client==b.client&&actor==b.actor;}
};
using CopPlan=std::array<CopMemberPlan,cop_party_limit>;
inline bool cop_plan_valid(const Pulse& event,const CopPlan& plan,std::size_t count)noexcept{
    if(!valid(event)||event.guest!=CopMember{}||(event.kind!=Kind::cop_repeat&&event.kind!=Kind::cop_final)||!count||count>plan.size())return false;
    for(std::size_t i=0;i<plan.size();++i){
        if(i<count){
            if(plan[i].member==CopMember{}||!plan[i].birth||!plan[i].step||!plan[i].client||!plan[i].actor||plan[i].actor==UINT16_MAX||
               (i&&!(plan[i-1].member<plan[i].member)))return false;
            for(std::size_t n=0;n<i;++n)if(plan[n].birth==plan[i].birth||plan[n].client==plan[i].client||plan[n].actor==plan[i].actor)return false;
        }else if(!(plan[i]==CopMemberPlan{}))return false;
    }
    return true;
}
inline Pulse cop_personal_pulse(Pulse source,const CopMemberPlan& member){
    source.guest=member.member;return source;
}
class CopPartyLedger final {
    std::optional<Pulse> last_;CopPlan plan_{};std::size_t count_{};
    std::array<Ledger,cop_party_limit> receipts_;
    Result result_=Result::unavailable;
    std::atomic<bool> busy_{false};
    std::atomic<std::uint64_t> fault_load_{0};
public:
    bool busy()const noexcept{return busy_.load(std::memory_order_acquire);}
    bool faulted_history(std::uint64_t load)const noexcept{
        const auto fault=fault_load_.load(std::memory_order_acquire);
        if(fault&&(!load||load<=fault))return true;
        for(const auto& r:receipts_)if(r.faulted_history(load))return true;
        return false;
    }
    std::optional<Result> replay(const Pulse& event,const CopPlan& plan,std::size_t count)const noexcept{
        if(!cop_plan_valid(event,plan,count)||busy())return Result::unavailable;
        if(!last_)return {};
        if(!event.world.same_history(last_->world)){
            if(!event.world.newer_history(last_->world))return Result::unavailable;
            if(faulted_history(event.world.load))return Result::recovery;
            return {};
        }
        if(result_==Result::recovery)return Result::recovery;
        if(event.serial<last_->serial)return Result::unavailable;
        if(event.serial==last_->serial)return event.same_event(*last_)&&count==count_&&plan==plan_?result_:Result::unavailable;
        if(!event.world.transport_current(last_->world)||event.kind!=last_->kind||event.stock_game<=last_->stock_game)return Result::unavailable;
        return {};
    }
    bool begin(const Pulse& event,const CopPlan& plan,std::size_t count){
        if(replay(event,plan,count))return false;
        last_=event;plan_=plan;count_=count;result_=Result::unavailable;
        busy_.store(true,std::memory_order_release);return true;
    }
    Ledger* receipt(const Pulse& event,std::size_t index)noexcept{
        return busy()&&last_&&*last_==event&&index<count_?&receipts_[index]:nullptr;
    }
    bool owns(const Pulse& personal,const Ledger* ledger,const CopMemberPlan& owner)const noexcept{
        if(!busy()||!last_||!ledger||personal.guest==CopMember{})return false;
        for(std::size_t n=0;n<count_;++n)if(ledger==&receipts_[n]&&personal.guest==plan_[n].member&&owner==plan_[n]){
            const auto& base=*last_;
            return personal.world==base.world&&personal.serial==base.serial&&personal.shelter==base.shelter&&personal.effect==base.effect&&
                personal.loss==base.loss&&personal.kind==base.kind&&personal.roster==base.roster&&personal.stock_game==base.stock_game&&personal.wave_birth==base.wave_birth&&personal.restored_final==base.restored_final;
        }
        return false;
    }
    // Actual previous complete cohort was present at the same stock tick.
    // This witness also permits a fault-only hold if the genuine final
    // cover proof is now missing, even when changed HP defeats ordinary
    // same-solve observation. Never grants another effect.
    bool precedes_final(const World& world,std::uint32_t serial,std::uint64_t stock_game)const noexcept{
        return !busy()&&last_&&(result_==Result::applied||result_==Result::sheltered)&&last_->kind==Kind::cop_repeat&&
            last_->world==world&&last_->stock_game==stock_game&&last_->serial!=UINT32_MAX&&last_->serial+1==serial&&
            !faulted_history(world.load);
    }
    // Genuine t185 repeat and final happen in the same update/physics solve.
    // Only the exact prior settled repeat receipt can bridge changed HP.
    std::optional<Readback> final_followup(const Pulse& event,const CopMemberPlan& owner)const{
        if(event.kind!=Kind::cop_final||event.restored_final||event.guest!=CopMember{}||!valid(event)||
           !precedes_final(event.world,event.serial,event.stock_game)||result_!=Result::applied)return {};
        for(std::size_t i=0;i<count_;++i){const auto& member=plan_[i];
            if(member.member==owner.member&&member.birth==owner.birth&&member.step==owner.step&&member.client==owner.client&&member.actor==owner.actor&&
               !member.sheltered){
                const auto hp=receipts_[i].readback(cop_personal_pulse(*last_,member));
                if(hp&&hp->before>0.f&&hp->after>0.f&&!hp->cop_marked)return hp;
                return {};
            }
        }
        return {};
    }
    Result finish(const Pulse& event){
        if(!busy()||!last_||!(*last_==event))return Result::unavailable;
        bool applied=false;
        for(std::size_t i=0;i<count_;++i){
            const auto personal=cop_personal_pulse(event,plan_[i]);const auto r=receipts_[i].replay(personal);
            if(!r||*r!=(plan_[i].sheltered?Result::sheltered:Result::applied))return fault(event);
            applied=applied||*r==Result::applied;
        }
        result_=applied?Result::applied:Result::sheltered;busy_.store(false,std::memory_order_release);return result_;
    }
    Result omit_repeat(const Pulse& event){
        if(!busy()||!last_||!(*last_==event)||event.kind!=Kind::cop_repeat)return fault(event);
        for(std::size_t i=0;i<count_;++i){
            const auto r=receipts_[i].replay(cop_personal_pulse(event,plan_[i]));
            if(receipts_[i].busy()||(r&&(*r==Result::applied||*r==Result::recovery)))return fault(event);
        }
        result_=Result::unavailable;busy_.store(false,std::memory_order_release);return result_;
    }
    // A verified terminal member already requested recovery. Do not poison
    // real common rollback with a fabricated fault or mutate another guest.
    Result terminal(const Pulse& event,std::size_t index){
        auto* r=receipt(event,index);if(!r)return fault(event);
        const auto hp=r->readback(cop_personal_pulse(event,plan_[index]));
        if(!hp||hp->after>0.f)return fault(event);
        result_=Result::recovery;busy_.store(false,std::memory_order_release);return result_;
    }
    Result fault(const Pulse& event)noexcept{
        if(last_&&*last_==event){
            fault_load_.store(event.world.load,std::memory_order_release);
            for(auto& r:receipts_)r.fault_active(event.world.load);
            result_=Result::recovery;busy_.store(false,std::memory_order_release);
        }
        return Result::recovery;
    }
};
inline CopPartyLedger& cop_repeat_party(){static CopPartyLedger value;return value;}
inline CopPartyLedger& cop_final_party(){static CopPartyLedger value;return value;}
inline bool cop_party_busy()noexcept{return cop_repeat_party().busy()||cop_final_party().busy();}
inline Ledger& first_wave_ledger(){static Ledger value;return value;}
// A witnessed original final-wave crossing in an exposed/conditional-only
// guest cannot evaluate the original personal survival conditions yet.
// Record uncertainty by actual stock history, not as HP or a death event.
inline std::atomic<std::uint64_t>& final_survival_fault_load(){static std::atomic<std::uint64_t> value{0};return value;}
inline void unresolved_final_survival(std::uint64_t load)noexcept{
    if(load&&load==native_load_serial())final_survival_fault_load().store(load,std::memory_order_release);
}
inline bool final_survival_faulted_history(std::uint64_t load)noexcept{
    const auto fault=final_survival_fault_load().load(std::memory_order_acquire);
    return fault&&(!load||load<=fault);
}
inline bool checkpoint_faulted()noexcept{
    const auto load=native_load_serial();
    return ledger().faulted_history(load)||psychic_ledger().faulted_history(load)||first_wave_ledger().faulted_history(load)||cop_repeat_party().faulted_history(load)||cop_final_party().faulted_history(load)||final_survival_faulted_history(load);
}
}
