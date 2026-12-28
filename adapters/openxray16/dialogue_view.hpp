#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <string>
#include <string_view>
#include <vector>

// No engine types here. Wire strings are always UTF-8. Legacy vanilla CoP uses
// one-byte font pages; translated mods may already emit UTF-8.
namespace oxrmp::dialogue_view {
using Rune = std::uint32_t;
inline constexpr Rune cp1251_head[] = {
 0x402,0x403,0x201a,0x453,0x201e,0x2026,0x2020,0x2021,0x20ac,0x2030,0x409,0x2039,0x40a,0x40c,0x40b,0x40f,
 0x452,0x2018,0x2019,0x201c,0x201d,0x2022,0x2013,0x2014,0xfffd,0x2122,0x459,0x203a,0x45a,0x45c,0x45b,0x45f,
 0xa0,0x40e,0x45e,0x408,0xa4,0x490,0xa6,0xa7,0x401,0xa9,0x404,0xab,0xac,0xad,0xae,0x407,
 0xb0,0xb1,0x406,0x456,0x491,0xb5,0xb6,0xb7,0x451,0x2116,0x454,0xbb,0x458,0x405,0x455,0x457
};
inline constexpr Rune cp1252_head[] = {
 0x20ac,0xfffd,0x201a,0x192,0x201e,0x2026,0x2020,0x2021,0x2c6,0x2030,0x160,0x2039,0x152,0xfffd,0x17d,0xfffd,
 0xfffd,0x2018,0x2019,0x201c,0x201d,0x2022,0x2013,0x2014,0x2dc,0x2122,0x161,0x203a,0x153,0xfffd,0x17e,0x178
};
inline Rune decode_byte(unsigned c,bool russian) {
 if(c<128) return c;
 if(russian) return c>=192?0x410+c-192:cp1251_head[c-128];
 return c>=160?c:cp1252_head[c-128];
}
// Return 0 for an ill-formed scalar. Callers must never split the last scalar.
inline std::size_t next(std::string_view s,std::size_t p,Rune& v) {
 if(p>=s.size()) return 0;
 unsigned a=static_cast<unsigned char>(s[p]);
 if(a<128){v=a;return 1;}
 unsigned n=a>=0xc2&&a<=0xdf?2:a>=0xe0&&a<=0xef?3:a>=0xf0&&a<=0xf4?4:0;
 if(!n||n>s.size()-p) return 0;
 v=a&(0x7fu>>n);
 for(unsigned i=1;i<n;++i){unsigned b=static_cast<unsigned char>(s[p+i]);if((b&0xc0)!=0x80)return 0;v=(v<<6)|(b&63);}
 if((n==3&&v<0x800)||(n==4&&v<0x10000)||(v>=0xd800&&v<=0xdfff)||v>0x10ffff)return 0;
 return n;
}
inline bool valid_utf8(std::string_view s){
 Rune cp=0;for(std::size_t p=0;p<s.size();){auto n=next(s,p,cp);if(!n)return false;p+=n;}return true;
}
inline bool append(std::string& o,Rune c,std::size_t max){
 char a[4];int n=0;if(c<128)a[n++]=char(c);else if(c<0x800){a[n++]=char(192|(c>>6));a[n++]=char(128|(c&63));}
 else if(c<0x10000){a[n++]=char(224|(c>>12));a[n++]=char(128|((c>>6)&63));a[n++]=char(128|(c&63));}
 else {a[n++]=char(240|(c>>18));a[n++]=char(128|((c>>12)&63));a[n++]=char(128|((c>>6)&63));a[n++]=char(128|(c&63));}
 if(o.size()+n>max)return false;
 o.append(a,n);return true;
}
inline bool blank(Rune c){return c<=32||(c>=0x7f&&c<=0xa0)||c==0x1680||(c>=0x2000&&c<=0x200a)||c==0x2028||c==0x2029||c==0x202f||c==0x205f||c==0x3000;}
inline bool invisible(Rune c){return c==0xad||c==0x61c||(c>=0x200b&&c<=0x200f)||(c>=0x202a&&c<=0x202e)||(c>=0x2060&&c<=0x206f)||c==0xfeff;}
inline constexpr std::size_t opening_text_limit=768;
// Ordinary stock captions retain their existing bounded elision policy.
// An offered opening may be larger, but must be normalized in full or
// rejected; never turn a truncated long original into a valid opening.
inline std::string clean(std::string_view in,std::size_t limit,bool utf8,bool russian,bool complete_opening=false) {
 const auto final_limit=std::min<std::size_t>(limit,complete_opening?opening_text_limit:384);
 if(complete_opening&&in.size()>2048)return {};
 // Normalize the whole bounded original first. Only afterwards enforce
 // 768 UTF-8 bytes; trailing spaces/markup at the boundary are not a
 // reason to accept a truncated line or reject a complete short one.
 limit=complete_opening?2048u*4u:final_limit;
 in=in.substr(0,complete_opening?2048:1024);std::string o;o.reserve(std::min(limit,in.size()*2));bool space=false;
 std::size_t p=0;
 for(;p<in.size()&&o.size()<limit;){
  // The engine replaces $$ACTION_...$$ by ESC + a binary action index.
  if(static_cast<unsigned char>(in[p])==27){p+=std::min<std::size_t>(2,in.size()-p);space=!o.empty();continue;}
  if(in.substr(p,3)=="%c["){auto end=in.find(']',p+3);if(end!=std::string_view::npos&&end-p<=64){p=end+1;continue;}}
  Rune c=0;std::size_t n=utf8?next(in,p,c):0;
  if(!n){c=utf8?'?':decode_byte(static_cast<unsigned char>(in[p]),russian);n=1;}p+=n;
  if(blank(c)){space=!o.empty();continue;}if(invisible(c))continue;
  if(space){if(!append(o,' ',limit)){if(complete_opening)return {};break;}space=false;}
  if(!append(o,c==0xfffd?'?':c,limit)){if(complete_opening)return {};break;}
 }
 if(complete_opening&&p<in.size())return {};
 while(!o.empty()&&o.back()==' ')o.pop_back();
 if(complete_opening&&o.size()>final_limit)return {};
 return o;
}
// Encoding detection must ignore the binary binding byte after the engine's
// action marker: it is not part of the surrounding translated character stream.
inline bool engine_utf8(std::string_view s){
 Rune cp=0;for(std::size_t p=0;p<s.size();){
  if(static_cast<unsigned char>(s[p])==27){p+=std::min<std::size_t>(2,s.size()-p);continue;}
  auto n=next(s,p,cp);if(!n)return false;p+=n;
 }return true;
}
inline std::string label(const char* raw,bool russian,std::size_t byteLimit) {
 if(!raw||!byteLimit)return {};
 std::size_t n=0;while(n<1024&&raw[n])++n;std::string_view s(raw,n);
 // A bounded scan may end just inside a UTF-8 character.
 if(n==1024&&!engine_utf8(s)){for(unsigned k=1;k<=3;++k){if(engine_utf8(s.substr(0,n-k))){s=s.substr(0,n-k);break;}}}
 return clean(s,byteLimit,engine_utf8(s),russian);
}
inline std::string wire(std::string_view utf8,std::size_t limit=256){return clean(utf8,limit,true,false);}
inline std::string opening_label(const char* raw,bool russian){
 if(!raw)return {};
 std::size_t n=0;while(n<2048&&raw[n])++n;if(n==2048)return {};
 const std::string_view text(raw,n);
 return clean(text,opening_text_limit,engine_utf8(text),russian,true);
}
inline std::string opening_wire(std::string_view utf8){
 if(utf8.size()>opening_text_limit||!valid_utf8(utf8))return {};
 return clean(utf8,opening_text_limit,true,false,true);
}
inline char legacy(Rune c,bool russian) {
 if(c<128)return char(c);
 // Both stock bitmap font pages have contiguous common alphabets. Width
 // measurement calls this for every glyph of every candidate wrapped row.
 if(russian&&c>=0x410&&c<=0x44f)return char(192+c-0x410);
 if(!russian&&c>=160&&c<=255)return char(c);
 for(unsigned i=128;i<(russian?192u:160u);++i)if(decode_byte(i,russian)==c)return char(i);
 return '?';
}
inline std::string for_font(std::string_view utf8,bool multi,bool russian){
 const auto s=wire(utf8);std::string o;Rune cp=0;
 for(std::size_t p=0;p<s.size();){auto n=next(s,p,cp);if(!n){cp='?';n=1;}p+=n;
  if(multi)append(o,cp<=0xffff?cp:'?',768);else o.push_back(legacy(cp,russian));}
 return o;
}
struct Notice {std::string text;std::uint64_t time=0;bool world=false;};
class Notices {
 std::deque<Notice> queue_;
public:
 static constexpr std::uint64_t life=6500,fade=1300;
 static unsigned alpha(const Notice& n,std::uint64_t now){
  const auto age=now>=n.time?now-n.time:0;
  if(age>=life)return 0;
  return age<=life-fade?255:std::max(1u,static_cast<unsigned>(255*(life-age)/fade));
 }
 void expire(std::uint64_t now){while(!queue_.empty()&&!alpha(queue_.front(),now))queue_.pop_front();}
 void add(std::string_view text,std::uint64_t now,bool world=false){expire(now);auto safe=wire(text);if(safe.empty())return;if(queue_.size()==3)queue_.pop_front();queue_.push_back({std::move(safe),now,world});}
 void discard_world(){queue_.erase(std::remove_if(queue_.begin(),queue_.end(),[](const Notice& n){return n.world;}),queue_.end());}
 const std::deque<Notice>& items()const{return queue_;}
 void clear(){queue_.clear();}
};
// Fit and elide safely by whole Unicode scalars, without guessing bitmap glyph widths.
template<class Width> std::vector<std::string> wrap(std::string_view input,float pixels,std::size_t maxRows,Width width){
 std::vector<std::string> out;auto text=wire(input);if(text.empty()||!std::isfinite(pixels)||pixels<=0||!maxRows)return out;
 auto fits=[&](std::string_view value){
  const float measured=width(value);return std::isfinite(measured)&&measured>=0.f&&measured<=pixels;
 };
 std::size_t start=0;
 while(start<text.size()&&out.size()<maxRows){
  const auto remaining=std::string_view(text).substr(start);
  if(fits(remaining)){out.emplace_back(remaining);break;}
  const bool last=out.size()+1==maxRows;const std::string tail=last?"...":"";
  // A measured substring (rather than a sum of isolated glyph widths)
  // follows the real font's spacing and preserves the whole ellipsis.
  std::size_t pos=0,fit=0,word=0;
  while(pos<remaining.size()){Rune c=0;auto n=next(remaining,pos,c);if(!n)break;
   auto prefix=std::string(remaining.substr(0,pos+n));while(!prefix.empty()&&prefix.back()==' ')prefix.pop_back();
   if(!fits(prefix+tail))break;
   if(c==' '&&pos)word=pos;
   pos+=n;fit=pos;
  }
  std::size_t take=fit;if(!last&&word&&word<=fit)take=word;
  if(!take){if(last&&fits(tail))out.push_back(tail);break;}
  auto row=std::string(remaining.substr(0,take));while(!row.empty()&&row.back()==' ')row.pop_back();
  if(!row.empty())out.push_back(row+tail);
  start+=take;while(start<text.size()&&text[start]==' ')++start;
 }
 return out;
}
// Full private opening text, unlike ordinary recent speech/option cards.
// Return every measured line with no ellipsis, preserving Unicode scalars.
// The caller exposes a small local scroll window into this bounded list.
template<class Width> std::vector<std::string> wrap_opening(std::string_view input,float pixels,Width width){
 std::vector<std::string> out;const auto text=opening_wire(input);
 if(text.empty()||!std::isfinite(pixels)||pixels<=0.f)return out;
 auto fits=[&](std::string_view value){
  const float measured=width(value);return std::isfinite(measured)&&measured>=0.f&&measured<=pixels;
 };
 std::size_t start=0;
 while(start<text.size()){
  const auto remaining=std::string_view(text).substr(start);
  if(fits(remaining)){out.emplace_back(remaining);break;}
  std::size_t pos=0,fit=0,word=0;
  while(pos<remaining.size()){
   Rune c=0;const auto n=next(remaining,pos,c);if(!n)return {};
   auto prefix=remaining.substr(0,pos+n);
   while(!prefix.empty()&&prefix.back()==' ')prefix.remove_suffix(1);
   if(!fits(prefix))break;
   if(c==' '&&pos)word=pos;
   pos+=n;fit=pos;
  }
  const auto take=word?word:fit;if(!take)return {};
  auto row=remaining.substr(0,take);while(!row.empty()&&row.back()==' ')row.remove_suffix(1);
  if(row.empty())return {};
  out.emplace_back(row);start+=take;while(start<text.size()&&text[start]==' ')++start;
 }
 return out;
}

}
