#pragma once
#include <optional>
// No wire IDs, callback names, NPC action or reward operation. The only public
// native entrypoint dispatch_native() owns the observation and never evaluates Lua.
namespace oxrmp::quest_actor_condition {
enum class Query {at_giver,one_personal_medkit};
enum class Intent {take,turn_in};
enum class Verdict {unavailable,not_satisfied,satisfied};
namespace detail {
struct Sample{bool counted;unsigned eligible;};
template<class FreshRead> Verdict dispatch(Query query,Intent intent,FreshRead&& read)noexcept{
    if(intent!=Intent::take&&intent!=Intent::turn_in)return Verdict::unavailable;
    const bool count=(query==Query::one_personal_medkit);
    if((!count&&query!=Query::at_giver)||(count&&intent!=Intent::turn_in))return Verdict::unavailable;
    try{
        const std::optional<Sample> sample=read(count);
        if(!sample||sample->counted!=count)return Verdict::unavailable;
        return !count||sample->eligible==1?Verdict::satisfied:Verdict::not_satisfied;
    }catch(...){return Verdict::unavailable;}
}
}
}
