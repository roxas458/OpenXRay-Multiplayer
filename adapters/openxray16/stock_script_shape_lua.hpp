#pragma once
#include <lua.hpp>
#include <luajit.h>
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
inline constexpr std::array money_amounts{100u,200u,300u,500u,700u,1000u,1500u,2000u,2500u,3000u,3500u,4000u,5000u,7500u,10000u,15000u,20000u};
inline constexpr std::string_view section(Supply x)noexcept{
    switch(x){
    case Supply::medkit:return "medkit";case Supply::bandage:return "bandage";case Supply::antirad:return "antirad";
    case Supply::bread:return "bread";case Supply::sausage:return "kolbasa";case Supply::tin:return "conserva";}
    return {};
}
enum class Role {dialogue_condition,root_action};
// Canonical story is deliberately not represented as a personal item owner.
// An original two-speaker direct method acts on member (first) or contact
// (second). Payment/reward plan is DATA, never authority to mutate either.
struct Plan {
    std::optional<Supply> required,debit,credit;
    std::uint32_t money{};bool money_transfer{},to_contact{};
    std::optional<std::uint32_t> minimum_money{}; // pure first-speaker read, not a payment
};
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
struct Code {std::vector<unsigned char> exact;unsigned params{};};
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
inline std::optional<Plan> review(lua_State* vm,std::string_view callback,Role role)noexcept{
    try{
        const auto actual=detail::actual(vm,callback);if(!actual)return {};
        detail::Scratch scratch;if(!scratch.vm)return {};
        if(role==Role::dialogue_condition){
            for(const auto k:supplies)if(detail::matches(scratch.vm,*actual,"return "+detail::item(k,"a")+" ~= nil"))return Plan{k,{},{},0,false};
            // Stock script_game_object_script3 binds money() directly to
            // CScriptGameObject::Money, i.e. first speaker's native get_money.
            // Compare exact local dumped prototypes, never run the callback.
            // Both written forms mean the same inclusive unsigned threshold.
            for(const auto n:money_amounts){
                const auto v=std::to_string(n);
                if(detail::matches(scratch.vm,*actual,"return a:money() >= "+v)||
                   detail::matches(scratch.vm,*actual,"return "+v+" <= a:money()")){
                    Plan predicate{};predicate.minimum_money=n;return predicate;
                }
            }
            return {};
        }
        if(role!=Role::root_action||actual->params<2||actual->params>4)return {};
        for(const auto k:supplies){
            if(detail::matches(scratch.vm,*actual,detail::transfer(k,"a","b")))return Plan{{},k,{},0,false};
            if(detail::matches(scratch.vm,*actual,detail::transfer(k,"b","a")))return Plan{{},{},k,0,false};
            for(const auto reward:supplies)if(k!=reward&&detail::matches(scratch.vm,*actual,detail::transfer(k,"a","b")+"; "+detail::transfer(reward,"b","a")))return Plan{{},k,reward,0,false};
        }
        // Recognize a bounded set of exact direct native reward patterns;
        // the transaction provider MUST prove persistent currency separately.
        for(const auto n:money_amounts){
            const auto v=std::to_string(n);
            if(detail::matches(scratch.vm,*actual,"b:transfer_money("+v+",a)"))return Plan{{},{},{},n,true};
            if(detail::matches(scratch.vm,*actual,"a:transfer_money("+v+",b)"))return Plan{{},{},{},n,true,true};
            if(detail::matches(scratch.vm,*actual,"a:give_money("+v+")"))return Plan{{},{},{},n,false};
        }
        return {};
    }catch(...){return {};}
}
}
