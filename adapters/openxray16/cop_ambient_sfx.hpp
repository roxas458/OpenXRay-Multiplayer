#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <string_view>
// Derived identities of the original environmental SFX references in the
// user's private CoP 1.6.02 environment/sound_channels.ltx and legacy
// weathers/env_ambient.ltx + snd_channels.ltx. No audio or retail file
// contents are packaged; audio is borrowed from the mounted stock assets.
namespace oxrmp::cop_ambient_sfx {
inline constexpr std::array<std::uint64_t,139> allowed{
    UINT64_C(0x040b77ec7cc98758),UINT64_C(0x040b79ec7cc98abe),UINT64_C(0x040b7aec7cc98c71),UINT64_C(0x04d14b065df191c4),
    UINT64_C(0x04d14c065df19377),UINT64_C(0x04d14d065df1952a),UINT64_C(0x05356f56772a3f79),UINT64_C(0x06d2c468220e2d54),
    UINT64_C(0x06d2c668220e30ba),UINT64_C(0x06d2c768220e326d),UINT64_C(0x07210c0297e9ab6d),UINT64_C(0x14595ccc6a041ceb),
    UINT64_C(0x14595dcc6a041e9e),UINT64_C(0x14595ecc6a042051),UINT64_C(0x1b95e8611fecc7df),UINT64_C(0x1b95e9611fecc992),
    UINT64_C(0x1b95ea611feccb45),UINT64_C(0x20a9bc79d76ac878),UINT64_C(0x20a9bd79d76aca2b),UINT64_C(0x20a9be79d76acbde),
    UINT64_C(0x3f98646b31095bc0),UINT64_C(0x3f98656b31095d73),UINT64_C(0x3f98666b31095f26),UINT64_C(0x410240c70b4e3bb0),
    UINT64_C(0x410243c70b4e40c9),UINT64_C(0x48f25849cd0b764d),UINT64_C(0x4b29d71a48b3eda4),UINT64_C(0x4b29da1a48b3f2bd),
    UINT64_C(0x51f514c350f9ee2b),UINT64_C(0x51f517c350f9f344),UINT64_C(0x51f519c350f9f6aa),UINT64_C(0x51f51ac350f9f85d),
    UINT64_C(0x5e07241a53d30e3b),UINT64_C(0x5e07251a53d30fee),UINT64_C(0x6288acdf7c3f5900),UINT64_C(0x6288addf7c3f5ab3),
    UINT64_C(0x6288aedf7c3f5c66),UINT64_C(0x6288afdf7c3f5e19),UINT64_C(0x6288b0df7c3f5fcc),UINT64_C(0x6288b1df7c3f617f),
    UINT64_C(0x65563b1a5794f750),UINT64_C(0x65563e1a5794fc69),UINT64_C(0x660d575688e44784),UINT64_C(0x660d5a5688e44c9d),
    UINT64_C(0x6903753e843075da),UINT64_C(0x69624b2a55dfa960),UINT64_C(0x69624e2a55dfae79),UINT64_C(0x70b27833a8f74fa0),
    UINT64_C(0x70b27b33a8f754b9),UINT64_C(0x71811a29dc9b7343),UINT64_C(0x71811b29dc9b74f6),UINT64_C(0x7fdb3650c6f2412c),
    UINT64_C(0x7fdb3750c6f242df),UINT64_C(0x7fdb3950c6f24645),UINT64_C(0x869df81d9b8dd884),UINT64_C(0x869dfa1d9b8ddbea),
    UINT64_C(0x869dfb1d9b8ddd9d),UINT64_C(0x875133a6282236a8),UINT64_C(0x875134a62822385b),UINT64_C(0x875135a628223a0e),
    UINT64_C(0x875138a628223f27),UINT64_C(0x875139a6282240da),UINT64_C(0x87513aa62822428d),UINT64_C(0x8a6d25da55e10613),
    UINT64_C(0x9994e9e6668965b0),UINT64_C(0x9994ece666896ac9),UINT64_C(0x9b7e1a41eaff23a4),UINT64_C(0xaa88bf15d4757db3),
    UINT64_C(0xaa88c015d4757f66),UINT64_C(0xaa88c115d4758119),UINT64_C(0xaa88c215d47582cc),UINT64_C(0xad37668c50b495f6),
    UINT64_C(0xad376c8c50b4a028),UINT64_C(0xad376d8c50b4a1db),UINT64_C(0xad376f8c50b4a541),UINT64_C(0xad37708c50b4a6f4),
    UINT64_C(0xad37718c50b4a8a7),UINT64_C(0xad37728c50b4aa5a),UINT64_C(0xad37738c50b4ac0d),UINT64_C(0xb0fb34568b21dcd4),
    UINT64_C(0xb0fb37568b21e1ed),UINT64_C(0xba2b089eb640c558),UINT64_C(0xba2b099eb640c70b),UINT64_C(0xba2b0a9eb640c8be),
    UINT64_C(0xba2b0e9eb640cf8a),UINT64_C(0xba2b0f9eb640d13d),UINT64_C(0xbb51814551c5c46c),UINT64_C(0xbe2a3d1c6893eb00),
    UINT64_C(0xbe2a3e1c6893ecb3),UINT64_C(0xbe2a401c6893f019),UINT64_C(0xbe2a411c6893f1cc),UINT64_C(0xbe2a431c6893f532),
    UINT64_C(0xbe2a441c6893f6e5),UINT64_C(0xc518b754b68f97cc),UINT64_C(0xc518b854b68f997f),UINT64_C(0xc518bd54b68fa1fe),
    UINT64_C(0xc518c254b68faa7d),UINT64_C(0xcd6bad83f24f4e30),UINT64_C(0xcd6baf83f24f5196),UINT64_C(0xcd6bb083f24f5349),
    UINT64_C(0xcd6bb183f24f54fc),UINT64_C(0xcd6bb283f24f56af),UINT64_C(0xcd6bb383f24f5862),UINT64_C(0xcd6bb583f24f5bc8),
    UINT64_C(0xd1ea18d73beead90),UINT64_C(0xd1ea19d73beeaf43),UINT64_C(0xd1ea1ad73beeb0f6),UINT64_C(0xd587fce97dd04473),
    UINT64_C(0xd587fde97dd04626),UINT64_C(0xdb67ea0b9e0b11b0),UINT64_C(0xdb67ed0b9e0b16c9),UINT64_C(0xdd8da5feaf0a777b),
    UINT64_C(0xde28094c783a5578),UINT64_C(0xde280b4c783a58de),UINT64_C(0xde280c4c783a5a91),UINT64_C(0xde280d4c783a5c44),
    UINT64_C(0xde280e4c783a5df7),UINT64_C(0xe1459ba2d4ec4d58),UINT64_C(0xe1459da2d4ec50be),UINT64_C(0xe1459ea2d4ec5271),
    UINT64_C(0xe6c3a91bafbcefa2),UINT64_C(0xe7a3a2f5b969ad03),UINT64_C(0xe7a3a3f5b969aeb6),UINT64_C(0xe7a3a4f5b969b069),
    UINT64_C(0xf02bd34c82a0a6b6),UINT64_C(0xf02bd44c82a0a869),UINT64_C(0xf02bd54c82a0aa1c),UINT64_C(0xf02bd64c82a0abcf),
    UINT64_C(0xf02bd74c82a0ad82),UINT64_C(0xf0ecf986574a01fb),UINT64_C(0xf0ecfa86574a03ae),UINT64_C(0xf0ecfb86574a0561),
    UINT64_C(0xf0ecfc86574a0714),UINT64_C(0xf4511468173cc331),UINT64_C(0xf8540b4c871ab89e),UINT64_C(0xf8540c4c871aba51),
    UINT64_C(0xf8540d4c871abc04),UINT64_C(0xf8540e4c871abdb7),UINT64_C(0xf854104c871ac11d),
};
inline bool stock_effect(std::string_view filename)noexcept{
    if(filename.size()<9||filename.size()>128)return false;
    if(filename.size()>4&&filename.substr(filename.size()-4)==".ogg")filename.remove_suffix(4);
    std::uint64_t h=UINT64_C(14695981039346656037);
    for(unsigned char c:filename){
        if(c=='\\')c='/';
        else if(c>='A'&&c<='Z')c=static_cast<unsigned char>(c-'A'+'a');
        if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='/'||c=='_'||c=='-'))return false;
        h^=c;h*=UINT64_C(1099511628211);
    }
    return std::binary_search(allowed.begin(),allowed.end(),h);
}
}
