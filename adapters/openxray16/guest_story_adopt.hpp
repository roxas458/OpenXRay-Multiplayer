#pragma once
#include <luabind/luabind.hpp>
#include <luabind/adopt_policy.hpp>
#include <stdexcept>
#include <type_traits>
namespace oxrmp::guest_story {
// Pinned luabind adopt_pointer takes Lua's ownership in to_cpp BEFORE
// invoking the bound C++ method. Deny a proven guest receiver *before* that
// conversion, not by dropping/deleting the adopted CGameTask afterwards.
template<class Receiver,class Guard> struct GuardedAdoptConverter:luabind::detail::adopt_pointer<void>{
    using Base=luabind::detail::adopt_pointer<void>;
    template<class T> T* to_cpp(lua_State* L,luabind::by_pointer<T> type,int index){
        if(Guard::active()){
            luabind::detail::pointer_converter receiver;
            const luabind::by_pointer<Receiver> kind{};
            if(receiver.match(L,kind,1)<0)throw std::runtime_error("guest story task receiver unavailable");
            const auto* actual=receiver.to_cpp(L,kind,1);
            if(!actual||Guard::denied(actual))throw std::runtime_error("stock quest ownership requires canonical story context");
        }
        return Base::to_cpp(L,type,index); // exact stock policy on allowed role
    }
};
template<class Receiver,class Guard> struct GuardedAdoptPolicy{
    template<class T,class Direction> struct specialize{
        using type=std::conditional_t<std::is_same_v<Direction,luabind::detail::lua_to_cpp>,GuardedAdoptConverter<Receiver,Guard>,luabind::detail::adopt_pointer<void,Direction>>;
    };
};
template<class Receiver,class Guard> using GuardedAdopt2=luabind::converter_policy_injector<2,GuardedAdoptPolicy<Receiver,Guard>>;
}
