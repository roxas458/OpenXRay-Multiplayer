#include "../adapters/openxray16/ground_target.hpp"
#include <cstdlib>
#define CHECK(x) do { if(!(x)) std::abort(); } while(false)
#include <limits>
using namespace oxrmp::ground_target;
int main(){
    const Point o{0,0,0},d{0,0,1};
    Row further{3,5,{{-.1f,-.2f,2.4f}},{{.1f,.2f,2.6f}}},closer=further;
    closer.owner=4;closer.low[2]=1.4f;closer.high[2]=1.6f;
    std::vector<Row> rows{further,closer};
    auto h=nearest(rows,o,d,9.f);CHECK(h && h->index==1 && h->distance>1.39f && h->distance<1.41f);
    CHECK(!nearest(rows,o,d,1.3f)); // actual stock target or wall in front
    CHECK(!nearest(rows,{1,0,0},d,9.f)); // parallel ray outside the small model
    CHECK(!nearest(rows,o,{0,0,-1},9.f));
    CHECK(!nearest(rows,o,{0,0,2},9.f));
    CHECK(!nearest(rows,o,d,std::numeric_limits<float>::quiet_NaN()));
    CHECK(!nearest(std::vector<Row>{Row{2,1,{{-.1f,-.1f,4.1f}},{{.1f,.1f,4.3f}}}},o,d,50.f)); // nearby only
    closer.high[0]=closer.low[0];CHECK(!nearest(std::vector<Row>{closer},o,d,9.f));
    further.low[1]=std::numeric_limits<float>::quiet_NaN();CHECK(!nearest(std::vector<Row>{further},o,d,9.f));
    // Same physical bounds: stable owner+token order, not network iteration order.
    closer=rows[1];further=closer;further.owner=2;CHECK(nearest(std::vector<Row>{closer,further},o,d,9.f)->index==1);
    closer.owner=0;CHECK(!nearest(std::vector<Row>{closer},o,d,9.f));
}
