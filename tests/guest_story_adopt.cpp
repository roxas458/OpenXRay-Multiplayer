#include "guest_story_adopt.hpp"
#include <luabind/luabind.hpp>
#include <lua.hpp>
#include <iostream>
#include <cstdlib>
using namespace luabind;
namespace {
struct Task {static int live,freed;Task(){++live;}~Task(){--live;++freed;}int id()const{return 17;}};
int Task::live=0;int Task::freed=0;
struct Receiver {int calls=0;Task* owned=nullptr;~Receiver(){luabind::luabind_delete(owned);}
    void give(Task* t,int){++calls;owned=t;}
    void give2(Task* t,int,int){++calls;owned=t;}
};
struct Guard {static bool deny,engaged;static bool active(){return engaged;}static bool denied(const Receiver*){return deny;}};
bool Guard::deny=true;bool Guard::engaged=true;
void* allocate(void*,const void* ptr,std::size_t n){if(!n){std::free(const_cast<void*>(ptr));return nullptr;}return std::realloc(const_cast<void*>(ptr),n);}
}
#define CHECK(x) do{if(!(x)){std::cerr<<"guest story adopt "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    luabind::allocator=&allocate;luabind::allocator_context=nullptr;
    auto* L=luaL_newstate();CHECK(L);luaL_openlibs(L);luabind::open(L);
    using Adopt=oxrmp::guest_story::GuardedAdopt2<Receiver,Guard>;
    module(L)[class_<Task>("Task").def(constructor<>()).def("id",&Task::id),
              class_<Receiver>("Receiver").def(constructor<>()).def("give",&Receiver::give,Adopt()).def("give",+[](Receiver* r,Task* t,int a,int b){r->give2(t,a,b);},Adopt())];
    const auto call=[&](const char* text){if(luaL_dostring(L,text)==0)return true;std::cerr<<(lua_tostring(L,-1)?lua_tostring(L,-1):"lua error")<<'\n';lua_pop(L,1);return false;};
    CHECK(call("r=Receiver();t=Task();assert(not pcall(r.give,r,t,0));assert(t:id()==17);"));
    CHECK(Task::live==1&&Task::freed==0); // denied before release; Lua still owns exact task
    CHECK(call("assert(not pcall(r.give,r,t,0,1));assert(t:id()==17);"));
    Guard::deny=false;CHECK(call("r:give(t,0); t=nil; collectgarbage('collect')"));CHECK(Task::live==1&&Task::freed==0);
    CHECK(call("r=nil;collectgarbage('collect')"));CHECK(Task::live==0&&Task::freed==1);
    Guard::deny=true;CHECK(call("r=Receiver();t=Task();assert(not pcall(r.give,r,t,0,1));t=nil;collectgarbage('collect');r=nil;collectgarbage('collect')"));
    CHECK(Task::live==0&&Task::freed==2); // denial retains Lua custody, even if caller abandons task
    // No explicit native role: original adopt conversion and overload remain unchanged.
    Guard::engaged=false;CHECK(call("r=Receiver();t=Task();r:give(t,0,1);t=nil;r=nil;collectgarbage('collect')"));
    CHECK(Task::live==0&&Task::freed==3);lua_close(L);std::cout<<"GUEST_STORY_ADOPT_OK actual pinned luabind ownership retained on denial, original adoption otherwise\n";
}
