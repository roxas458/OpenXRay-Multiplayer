#include "oxrmp/protocol.hpp"
namespace oxrmp {
namespace {
void put(Bytes& b, std::uint64_t n, unsigned count) {
    for(unsigned i=0;i<count;++i) b.push_back(static_cast<std::uint8_t>(n>>(8*i)));
}
bool text_ok(const std::string& s) {
    if(s.empty() || s.size()>128) return false;
    for(unsigned char c:s) if(c<33 || c>126) return false;
    return true;
}
bool profile_ok(const Profile& p) {
    return static_cast<unsigned>(p.game)<=static_cast<unsigned>(Game::custom)
        && p.protocol!=0 && text_ok(p.adapter) && text_ok(p.manifest);
}
}
Bytes encode(const Message& m) {
    auto k=static_cast<unsigned>(m.kind);
    if(k<1 || k>6) return {};
    Bytes b{'O','X',2,static_cast<std::uint8_t>(k)};
    if(m.kind==Kind::hello) {
        if(m.id || !profile_ok(m.profile)) return {};
        b.push_back(static_cast<std::uint8_t>(m.profile.game));
        put(b,m.profile.protocol,4);
        for(const auto* s:{&m.profile.adapter,&m.profile.manifest}) {
            b.push_back(static_cast<std::uint8_t>(s->size()));
            b.insert(b.end(),s->begin(),s->end());
        }
    } else {
        if(!m.id) return {};
        put(b,m.id,8);
    }
    return b;
}
std::optional<Message> decode(const std::uint8_t* d, std::size_t n) {
    if(!d || n<4 || n>max_packet || d[0]!='O' || d[1]!='X' || d[2]!=2 || d[3]<1 || d[3]>6)
        return std::nullopt;
    Message m{static_cast<Kind>(d[3])};
    std::size_t i=4;
    auto get=[&](unsigned count) {
        std::uint64_t x=0;
        for(unsigned j=0;j<count;++j) x|=std::uint64_t(d[i++])<<(8*j);
        return x;
    };
    if(m.kind==Kind::hello) {
        if(n<11) return std::nullopt;
        m.profile.game=static_cast<Game>(d[i++]);
        m.profile.protocol=static_cast<std::uint32_t>(get(4));
        for(auto* s:{&m.profile.adapter,&m.profile.manifest}) {
            if(i>=n) return std::nullopt;
            const auto len=d[i++];
            if(!len || len>128 || len>n-i) return std::nullopt;
            s->assign(reinterpret_cast<const char*>(d+i),len); i+=len;
        }
        if(i!=n || !profile_ok(m.profile)) return std::nullopt;
    } else {
        if(n!=12) return std::nullopt;
        m.id=get(8);
        if(!m.id) return std::nullopt;
    }
    return m;
}
}
