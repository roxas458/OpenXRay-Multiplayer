#include "quest_actor_condition.hpp"
#include <iostream>
using namespace oxrmp::quest_actor_condition;
#define C(x) do{if(!(x)){std::cerr<<"quest condition line "<<__LINE__<<'\n';return 1;}}while(false)
int main(){
 C(result({},{}).item==Item::unbound);C(result({},1u).item==Item::one);
 C(result({},0u).item==Item::missing);C(result({},2u).item==Item::multiple);
 C(result({},1u).stock==Stock::unknown);
 C(result(0u,1u).stock==Stock::no_declared_callbacks);C(!result(0u,1u).can_run_stock_turn_in());
 C(result(1u,1u).stock==Stock::opaque_script);C(result(4u,1u).stock==Stock::global_actor);
 C(result(5u,1u).stock==Stock::global_and_script);C(result(128u,1u).stock==Stock::unknown);
 std::cout<<"actor-local item observation never confers stock quest/action authority\n";
}
