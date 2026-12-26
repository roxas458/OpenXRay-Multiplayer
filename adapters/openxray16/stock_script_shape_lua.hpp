#pragma once
#include "stock_member_predicates.hpp"
#include <lua.hpp>
#include <luajit.h>
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// The pinned engine's stock Lua bindings are the ONLY semantics modeled.
// Inspect an already loaded local callback by exact prototype comparison;
// do not invoke it, lazily load a script, resolve metamethods, guess function
// names, or rewrite db.actor. This is not a general Lua interpreter.
namespace oxrmp::stock_script_shape {
enum class Supply {medkit,bandage,antirad,bread,sausage,tin};
inline constexpr std::array supplies{Supply::medkit,Supply::bandage,Supply::antirad,Supply::bread,Supply::sausage,Supply::tin};
// Prior exact templates remain a conservative fallback if a numeric
// constant pool (rather than an immediate integer) is present.
inline constexpr std::array legacy_money_literals{100u,200u,300u,500u,700u,1000u,1500u,2000u,2500u,3000u,3500u,4000u,5000u,7500u,10000u,15000u,20000u};
inline constexpr std::string_view section(Supply x)noexcept{
    switch(x){
    case Supply::medkit:return "medkit";case Supply::bandage:return "bandage";case Supply::antirad:return "antirad";
    case Supply::bread:return "bread";case Supply::sausage:return "kolbasa";case Supply::tin:return "conserva";}
    return {};
}
enum class Role {dialogue_condition,root_action,direct_info_action};
// Canonical story is deliberately not represented as a personal item owner.
// An original two-speaker direct method acts on member (first) or contact
// (second). Payment/reward plan is DATA, never authority to mutate either.
enum class InfoMethod {has,not_has,dont_has,not_dont_has};
struct InfoTest{
    std::string id;InfoMethod method{};
    bool expects_present()const noexcept{return method==InfoMethod::has||method==InfoMethod::not_dont_has;}
    std::string identity()const{
        switch(method){
        case InfoMethod::has:return "story_has="+id;
        case InfoMethod::not_has:return "story_not_has="+id;
        case InfoMethod::dont_has:return "story_dont_has="+id;
        case InfoMethod::not_dont_has:return "story_not_dont="+id;
        }
        return {};
    }
};
struct InfoGive{std::string id;bool returned{},disable{};}; // exact bound give/disable_info_portion, no arbitrary action
struct Plan {
    std::optional<Supply> required,debit,credit;
    std::uint32_t money{};bool money_transfer{},to_contact{};
    std::optional<std::uint32_t> minimum_money{}; // pure first-speaker read, not a payment
    std::optional<InfoTest> info_test{}; // shared campaign flag, not a guest-local info owner
    std::optional<InfoGive> info_give{}; // one direct canonical story effect; may precede exact terminal credit
    std::optional<Supply> absent{}; // pure absence of a closed supported item
    std::optional<CommunityTest> community_test{}; // exact local first-speaker read
};
// Only data returned by review against the pinned direct native money
// prototypes qualifies for this PURE credit path. The independently
// reviewed native physical transfer recipe is separate, never a fee,
// extra info action or arbitrary Lua.
inline bool pure_terminal_credit(const Plan& p)noexcept{
    return p.money&&p.money<=20000u&&!p.to_contact&&!p.required&&!p.debit&&!p.credit&&
        !p.minimum_money&&!p.info_test&&!p.info_give&&!p.absent&&!p.community_test;
}
namespace detail {
struct Raw {
    std::array<unsigned char,8192> bytes{};std::size_t n{};
};
inline int write(lua_State*,const void* input,std::size_t n,void* context)noexcept{
    auto& out=*static_cast<Raw*>(context);if(n>out.bytes.size()-out.n)return 1;
    std::memcpy(out.bytes.data()+out.n,input,n);out.n+=n;return 0;
}
inline bool number(const Raw& raw,std::size_t& pos,std::uint32_t& out,std::size_t end)noexcept{
    out=0;for(unsigned i=0;i<5;++i){
        if(pos>=end)return false;
        const auto b=raw.bytes[pos++];if(i==4&&(b&0xf0u))return false;
        out|=std::uint32_t(b&127u)<<(7*i);
        if(!(b&128u))return !i||b!=0;
    }return false;
}
inline std::vector<std::uint32_t> money_literal_candidates(const Raw& raw,std::size_t p,std::size_t end,std::uint32_t count,bool big_endian){
    // LuaJIT bytecode words are 32-bit; an AD instruction's D occupies
    // bits 16..31 (KSHORT is a signed immediate). Extract every bounded
    // *candidate*, not an instruction classification. Other operands can
    // happen to look like amounts: no candidate is an effect until the
    // COMPLETE locally regenerated prototype matches exactly below.
    if(count>64||p>end||end>raw.n||end>raw.bytes.size()||count>(end-p)/4)return {};
    std::vector<std::uint32_t> out;
    for(std::uint32_t i=0;i<count;++i){
        const auto* word=raw.bytes.data()+p+std::size_t(i)*4;
        const auto candidate=big_endian?(std::uint32_t(word[0])<<8)|word[1]:std::uint32_t(word[2])|(std::uint32_t(word[3])<<8);
        if(candidate&&candidate<=20000u&&std::find(out.begin(),out.end(),candidate)==out.end())out.push_back(candidate);
    }
    return out;
}
struct Code {
    std::vector<unsigned char> exact;unsigned params{};
    std::vector<std::string> string_constants; // only an exact all-string leaf constant stream
    std::vector<std::uint32_t> money_literals; // host-local bounded candidates, never a peer amount
};
inline bool bounded_info_id(std::string_view s)noexcept{
    // Match stock symbolic flag characters; reserve room for the precise
    // review prefix (Frame.reviewed <=128). No quote, escape, newline or NUL
    // may ever enter a generated literal template.
    if(s.empty()||s.size()>112)return false;
    for(const char c:s)if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.'||c==':'))return false;
    return true;
}
inline std::vector<std::string> pure_strings(const Raw& raw,std::size_t p,std::size_t end,std::uint32_t gc,std::uint32_t num){
    // Pinned LuaJIT 5a5cd82 src/lj_bcdump.h: KGC string type=5+byte length;
    // after instructions and zero upvalue slots. Direct method+literal plus
    // at most one reward method has <=3 strings; the closed integer reward
    // values fit the LuaJIT immediate signed short range. Reject all other
    // constant kinds here. Extracting a literal is NOT authorization; the
    // COMPLETE prototype must still match a fixed local template.
    if(!gc||gc>3||num||p>end)return {};
    std::vector<std::string> out;
    while(gc--){
        std::uint32_t type{};if(!number(raw,p,type,end)||type<5)return {};
        const auto n=type-5;if(!n||n>112||n>end-p)return {};
        const std::string value(reinterpret_cast<const char*>(raw.bytes.data()+p),n);
        if(!bounded_info_id(value))return {};
        out.push_back(value);p+=n;
    }
    if(p!=end)return {};
    return out;
}
// LuaJIT bytecode dump v2 (lj_bcdump.h). Compare complete flags, prototype
// instruction stream and all constants; remove ONLY chunk name/debug spans.
// One leaf prototype, no upvalues, children, varargs, FFI, unknown format.
// Bytecode is never loaded/re-executed from the inspected game VM.
inline std::optional<Code> normalized(const Raw& raw){
    if(raw.n<9||raw.bytes[0]!=0x1b||raw.bytes[1]!='L'||raw.bytes[2]!='J'||raw.bytes[3]!=2)return {};
    std::size_t p=4;std::uint32_t flags{},length{};
    if(!number(raw,p,flags,raw.n)||(flags&~11u))return {}; // BE, STRIP, FR2, not FFI
    if(!(flags&2u)){if(!number(raw,p,length,raw.n)||length>raw.n-p)return {};p+=length;}
    if(!number(raw,p,length,raw.n)||length<7||length>=raw.n-p)return {};
    const auto begin=p,end=p+length;if(end+1!=raw.n||raw.bytes[end])return {}; // exactly one proto
    const auto proto=raw.bytes[p++],params=raw.bytes[p++];++p; // frame size included in comparison
    if(proto||params<1||params>5||raw.bytes[p++])return {}; // no captures
    std::uint32_t gc{},num{},bc{};
    if(!number(raw,p,gc,end)||!number(raw,p,num,end)||!number(raw,p,bc,end)||!bc||gc>16||num>16||bc>64)return {};
    const auto prefix=p;std::uint32_t debug{},first{},lines{};
    if(!(flags&2u)&&(!number(raw,p,debug,end)||(debug&&(!number(raw,p,first,end)||!number(raw,p,lines,end)))))return {};
    if(debug>end-p||std::size_t(bc)*4>end-p-debug)return {};
    Code result;result.params=params;result.exact.reserve(length+1);
    result.exact.push_back(static_cast<unsigned char>(flags&~2u));
    result.exact.insert(result.exact.end(),raw.bytes.begin()+begin,raw.bytes.begin()+prefix);
    result.exact.insert(result.exact.end(),raw.bytes.begin()+p,raw.bytes.begin()+end-debug);
    result.string_constants=pure_strings(raw,p+std::size_t(bc)*4,end-debug,gc,num);
    result.money_literals=money_literal_candidates(raw,p,end-debug,bc,(flags&1u)!=0);
    // No generic numeric-constant decoder. Preserve previously supported
    // closed templates for those prototypes with a numeric pool. New exact
    // immediate integer candidates cover all bounded original short literals.
    if(num)for(const auto amount:legacy_money_literals)
        if(std::find(result.money_literals.begin(),result.money_literals.end(),amount)==result.money_literals.end())result.money_literals.push_back(amount);
    return result;
}
inline bool identifier(std::string_view s)noexcept{
    if(s.empty()||s.size()>128||s.front()=='.'||s.back()=='.')return false;
    bool initial=true;unsigned parts=1;for(char c:s){
        if(c=='.'){if(initial||++parts>8)return false;initial=true;continue;}
        const bool alpha=(c>='a'&&c<='z')||(c>='A'&&c<='Z')||c=='_';
        if(!alpha&&(initial||c<'0'||c>'9'))return false;
        initial=false;
    }return !initial;
}
struct Read {std::string_view name;Raw raw;bool ok{};};
inline int raw_read(lua_State* vm){
    auto* r=static_cast<Read*>(lua_touserdata(vm,1));if(!r||!lua_checkstack(vm,4))return 0;
    lua_pushvalue(vm,LUA_GLOBALSINDEX);
    std::size_t start=0;
    while(start<r->name.size()){
        if(!lua_istable(vm,-1))return 0;
        auto end=r->name.find('.',start);if(end==std::string_view::npos)end=r->name.size();
        lua_pushlstring(vm,r->name.data()+start,end-start);lua_rawget(vm,-2);lua_remove(vm,-2);
        start=end+1;
    }
    if(!lua_isfunction(vm,-1)||lua_iscfunction(vm,-1))return 0;
    r->ok=lua_dump(vm,write,&r->raw)==0;return 0;
}
inline std::optional<Code> actual(lua_State* vm,std::string_view name){
    if(!vm||!identifier(name)||lua_gethook(vm))return {}; // no active script hook
    // Raw lookup does not evaluate Lua __index or engine lazy lookup. Keep GC
    // finalizers out of this owner-frame inspection, preserve preexisting mode.
    const int top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
    lua_gc(vm,LUA_GCSTOP,0);Read r{name,{},{}};const auto code=lua_cpcall(vm,raw_read,&r);
    lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
    if(code||!r.ok)return {};
    return normalized(r.raw);
}
struct Scratch{lua_State* vm=luaL_newstate();~Scratch(){if(vm)lua_close(vm);}Scratch()=default;Scratch(const Scratch&)=delete;};
inline bool matches(lua_State* scratch,const Code& actual,const std::string& body){
    if(!scratch)return false;
    // Our fixed generated templates only. Never compile externally supplied
    // source or run the inspected callback in any VM. No libraries opened.
    static constexpr std::array<std::string_view,5> params{"a","a,b","a,b,c","a,b,c,d","a,b,c,d,e"};
    const auto source=std::string("return function(")+std::string(params[actual.params-1])+") "+body+" end";
    lua_settop(scratch,0);
    if(luaL_loadbuffer(scratch,source.data(),source.size(),"=oxrmp_reviewed_native_shape")||lua_pcall(scratch,0,1,0))return false;
    Raw raw;if(lua_dump(scratch,write,&raw))return false;
    const auto expected=normalized(raw);return expected&&actual.exact==expected->exact;
}
inline std::string item(Supply s,const char* owner){return std::string(owner)+":object(\""+std::string(section(s))+"\")";}
inline std::string transfer(Supply s,const char* from,const char* to){return std::string(from)+":transfer_item("+item(s,from)+","+to+")";}
}
// A terminal stock CoP two-speaker close; no Lua function is invoked.
// Exact installed function name and complete local leaf code (including its
// arity and both receiver identities), not an allowlist by symbol alone.
inline bool stock_close_pair(lua_State* vm,std::string_view callback)noexcept{
    if(callback!="dialogs.break_dialog")return false;
    try{
        const auto actual=detail::actual(vm,callback);
        if(!actual||actual->params!=3)return false;
        detail::Scratch scratch;
        return detail::matches(scratch.vm,*actual,"a:stop_talk(); b:stop_talk()");
    }catch(...){return false;}
}
inline std::optional<Plan> review(lua_State* vm,std::string_view callback,Role role)noexcept{
    try{
        const auto actual=detail::actual(vm,callback);if(!actual)return {};
        detail::Scratch scratch;if(!scratch.vm)return {};
        if(role==Role::dialogue_condition){
            // Match only the exact pinned stock boolean bindings. Candidate
            // literal is extracted from actual local stripped prototype; the
            // entire regenerated prototype proves it is a direct first-
            // speaker method, with no global, upvalue or dynamic evaluation.
            for(const auto& id:actual->string_constants){
                const auto literal="(\""+id+"\")";
                for(const auto method:{InfoMethod::has,InfoMethod::not_has,InfoMethod::dont_has,InfoMethod::not_dont_has}){
                    const bool positive_method=method==InfoMethod::has||method==InfoMethod::not_has;
                    const auto* name=positive_method?"has_info":"dont_has_info";
                    if(std::find(actual->string_constants.begin(),actual->string_constants.end(),name)==actual->string_constants.end())continue;
                    const bool negate=method==InfoMethod::not_has||method==InfoMethod::not_dont_has;
                    const auto body=std::string(negate?"return not a:":"return a:")+name+literal;
                    if(detail::matches(scratch.vm,*actual,body)){
                        Plan predicate{};predicate.info_test=InfoTest{id,method};return predicate;
                    }
                }
            }
            // The pinned stock method returns its actual CInventoryOwner
            // CharacterInfo().Community().id(), never a peer-provided name.
            if(std::find(actual->string_constants.begin(),actual->string_constants.end(),"character_community")!=actual->string_constants.end()){
                for(const auto& id:actual->string_constants)if(valid_community_id(id)){
                    const auto literal="\""+id+"\"";
                    for(const bool equals:{true,false}){
                        const std::string op=equals?" == ":" ~= ";
                        if(detail::matches(scratch.vm,*actual,"return a:character_community()"+op+literal)||
                           detail::matches(scratch.vm,*actual,"return "+literal+op+"a:character_community()")){
                            Plan predicate{};predicate.community_test=CommunityTest{id,equals};return predicate;
                        }
                    }
                }
            }
            for(const auto k:supplies){
                const auto object=detail::item(k,"a");
                if(detail::matches(scratch.vm,*actual,"return "+object+" ~= nil"))return Plan{k,{},{},0,false};
                // A missing physical item is not an unknown inventory. The
                // typed native caller requires complete actual managed custody.
                if(detail::matches(scratch.vm,*actual,"return "+object+" == nil")||
                   detail::matches(scratch.vm,*actual,"return nil == "+object)){
                    Plan predicate{};predicate.absent=k;return predicate;
                }
            }
            // Stock script_game_object_script3 binds money() directly to
            // CScriptGameObject::Money, i.e. first speaker's native get_money.
            // Compare exact local dumped prototypes, never run the callback.
            // Both written forms mean the same inclusive unsigned threshold.
            for(const auto n:actual->money_literals){
                const auto v=std::to_string(n);
                if(detail::matches(scratch.vm,*actual,"return a:money() >= "+v)||
                   detail::matches(scratch.vm,*actual,"return "+v+" <= a:money()")){
                    Plan predicate{};predicate.minimum_money=n;return predicate;
                }
            }
            return {};
        }
        if((role!=Role::root_action&&role!=Role::direct_info_action)||actual->params>4)return {};
        // A single, exact original first-speaker disable_info_portion
        // is independently classified, never composed with a second
        // info/money/item effect or an XML give_info.
        if(role==Role::direct_info_action&&std::find(actual->string_constants.begin(),actual->string_constants.end(),"disable_info_portion")!=actual->string_constants.end()){
            for(const auto& id:actual->string_constants){
                const auto body="a:disable_info_portion(\""+id+"\")";
                for(const bool returned:{false,true})if(detail::matches(scratch.vm,*actual,returned?"return "+body:body)){
                    Plan info{};info.info_give=InfoGive{id,returned,true};return info;
                }
            }
        }
        // Pinned CPhraseDialog::SayPhrase supplies the current speaker first;
        // CDialogScriptHelper::Action invokes functor<void>. The exact bound
        // method is give_info_portion (NOT give_info). Both direct call and
        // a returned call have the same single effect; return is discarded.
        if(std::find(actual->string_constants.begin(),actual->string_constants.end(),"give_info_portion")!=actual->string_constants.end()){
            for(const auto& id:actual->string_constants){
                const auto body="a:give_info_portion(\""+id+"\")";
                for(const bool returned:{false,true})if(detail::matches(scratch.vm,*actual,returned?"return "+body:body)){
                    Plan info{};info.info_give=InfoGive{id,returned};return info;
                }
                // The exact same action-only terminal callback may credit
                // the member or pay the same NPC AFTER the one canonical
                // flag. Native task state, real wallet/counterparty, and
                // one-shot receipt are independently required. Never add
                // this shape to XML give_info, reverse the order or run Lua.
                if(role!=Role::direct_info_action)continue;
                const bool transfer=actual->params>=2&&std::find(actual->string_constants.begin(),actual->string_constants.end(),"transfer_money")!=actual->string_constants.end();
                const bool mint=std::find(actual->string_constants.begin(),actual->string_constants.end(),"give_money")!=actual->string_constants.end();
                if(!transfer&&!mint)continue;
                const auto info_then_reward=body+"; ";
                for(const auto amount:actual->money_literals){
                    const auto v=std::to_string(amount);
                    const bool transferred=transfer&&detail::matches(scratch.vm,*actual,info_then_reward+"b:transfer_money("+v+",a)");
                    const bool charged=!transferred&&transfer&&detail::matches(scratch.vm,*actual,info_then_reward+"a:transfer_money("+v+",b)");
                    if(transferred||charged||(mint&&detail::matches(scratch.vm,*actual,info_then_reward+"a:give_money("+v+")"))){
                        Plan info{};info.info_give=InfoGive{id,false};info.money=amount;
                        info.money_transfer=transferred||charged;info.to_contact=charged;return info;
                    }
                }
            }
        }
        // No other script-only inventory/currency action. Do not run the
        // expensive legacy payment-template scan for an unsupported action.
        if(role==Role::direct_info_action||actual->params<2)return {};
        for(const auto k:supplies){
            if(detail::matches(scratch.vm,*actual,detail::transfer(k,"a","b")))return Plan{{},k,{},0,false};
            if(detail::matches(scratch.vm,*actual,detail::transfer(k,"b","a")))return Plan{{},{},k,0,false};
            for(const auto reward:supplies)if(k!=reward&&detail::matches(scratch.vm,*actual,detail::transfer(k,"a","b")+"; "+detail::transfer(reward,"b","a")))return Plan{{},k,reward,0,false};
        }
        // Recognize exact direct native money patterns with bounded integer
        // literals from this prototype; not a hardcoded price list. The
        // transaction provider MUST prove persistent currency separately.
        for(const auto n:actual->money_literals){
            const auto v=std::to_string(n);
            if(detail::matches(scratch.vm,*actual,"b:transfer_money("+v+",a)"))return Plan{{},{},{},n,true};
            if(detail::matches(scratch.vm,*actual,"a:transfer_money("+v+",b)"))return Plan{{},{},{},n,true,true};
            if(detail::matches(scratch.vm,*actual,"a:give_money("+v+")"))return Plan{{},{},{},n,false};
        }
        // Narrow original turn-in followed by one actual credit. Reject
        // reward-before-transfer, third effects, debit plus money payment,
        // unsupported sections and arbitrary Lua. The byte search only
        // avoids compiling irrelevant templates; full prototype equality
        // below is the ONLY authorization for these two exact effects.
        const auto mentions=[&](std::string_view word){
            return std::search(actual->exact.begin(),actual->exact.end(),word.begin(),word.end())!=actual->exact.end();
        };
        if(mentions("transfer_item")&&(mentions("transfer_money")||mentions("give_money")))for(const auto k:supplies){
            if(!mentions(section(k)))continue;
            const auto item_then_reward=detail::transfer(k,"a","b")+"; ";
            for(const auto n:actual->money_literals){
                const auto v=std::to_string(n);
                if(mentions("transfer_money")&&detail::matches(scratch.vm,*actual,item_then_reward+"b:transfer_money("+v+",a)"))return Plan{{},k,{},n,true};
                if(mentions("give_money")&&detail::matches(scratch.vm,*actual,item_then_reward+"a:give_money("+v+")"))return Plan{{},k,{},n,false};
            }
        }
        return {};
    }catch(...){return {};}
}
}
