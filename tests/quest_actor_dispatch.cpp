#include "quest_actor_dispatch.hpp"
#include <cstdlib>
#include <iostream>
using namespace oxrmp::quest_actor_condition;
#define C(x) do{if(!(x)){std::cerr<<"participant predicate line "<<__LINE__<<'\n';return 1;}}while(false)
int main(){
 unsigned reads=0;
 const auto missing=[&](bool counted){++reads;return detail::Sample{counted,0};};
 C(detail::dispatch(Query::one_personal_medkit,Intent::take,missing)==Verdict::unavailable&&reads==0);
 C(detail::dispatch(static_cast<Query>(99),Intent::turn_in,missing)==Verdict::unavailable&&reads==0);
 C(detail::dispatch(Query::at_giver,static_cast<Intent>(99),missing)==Verdict::unavailable&&reads==0);
 C(detail::dispatch(Query::at_giver,Intent::take,missing)==Verdict::satisfied&&reads==1);
 C(detail::dispatch(Query::one_personal_medkit,Intent::turn_in,missing)==Verdict::not_satisfied&&reads==2);
 for(unsigned n:{1u,2u}){
     const auto read=[&](bool counted){++reads;return detail::Sample{counted,n};};
     C(detail::dispatch(Query::one_personal_medkit,Intent::turn_in,read)==(n==1?Verdict::satisfied:Verdict::not_satisfied));
 }
 C(detail::dispatch(Query::one_personal_medkit,Intent::turn_in,[](bool){return detail::Sample{false,1};})==Verdict::unavailable);
 C(detail::dispatch(Query::at_giver,Intent::take,[](bool)->std::optional<detail::Sample>{return {};})==Verdict::unavailable);
 C(detail::dispatch(Query::at_giver,Intent::take,[](bool)->detail::Sample{throw 1;})==Verdict::unavailable);
 std::cout<<"two host-authored predicates; stale/missing input, unknown operations, duplicate stock and script fallback rejected\n";
}
