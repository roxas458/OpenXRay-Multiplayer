#pragma once
#include "dialogue_view.hpp"
#include "oxrmp/journal.hpp"
#include <memory>

// This projection is read-only. Navigation changes only the local cursor, never
// the host’s tracked objective. Neither host nor visitor stores engine pointers.
namespace oxrmp::journal_view {
enum class Action { none,toggle,back,previous,next,page_up,page_down,first,last,details };
class Model {
    bool open_=false,details_=false;
    std::size_t index_=0,detail_line_=0;
    std::shared_ptr<const JournalBook> book_;
public:
    bool open() const { return open_; }
    bool detailed() const { return details_; }
    std::size_t index() const { return index_; }
    std::size_t line() const { return detail_line_; }
    const JournalBook* book() const { return book_.get(); }
    const JournalRow* item() const {
        return book_ && index_<book_->rows.size()? &book_->rows[index_] : nullptr;
    }
    void clear() { *this=Model{}; }
    bool update(const JournalBook& b) {
        if(book_ && book_->epoch==b.epoch && book_->revision==b.revision) return false;
        const auto* old=book_&&book_->epoch==b.epoch?item():nullptr;
        std::size_t at=0; bool found=false;
        if(!b.rows.empty()) {
            if(old) {
                at=std::min(index_,b.rows.size()-1);
                for(std::size_t i=0;i<b.rows.size();++i)
                    if(old->key==b.rows[i].key && old->objective==b.rows[i].objective) {
                        at=i;found=true;break;
                    }
            } else {
                // Both the tracked task and its active objective can be flagged.
                for(std::size_t i=0;i<b.rows.size();++i) if(b.rows[i].selected) {
                    at=i;if(b.rows[i].objective) break;
                }
            }
        }
        if(!found || (old && old->description!=b.rows[at].description)) {
            detail_line_=0;if(!found)details_=false;
        }
        index_=at;book_=std::make_shared<const JournalBook>(b);return true;
    }
    // Local view focus, never host's selected/active objective. The exact
    // receive identity includes occurrence and objective, not array index.
    bool focus(const JournalKey& key,std::uint16_t objective) {
        if(!book_)return false;
        for(std::size_t i=0;i<book_->rows.size();++i){
            const auto& row=book_->rows[i];
            if(row.key==key&&row.objective==objective){
                if(index_!=i){index_=i;details_=false;detail_line_=0;}
                return true;
            }
        }
        return false;
    }
    bool press(Action a,std::size_t step,std::size_t last_detail=0) {
        if(a==Action::none) return false;
        if(a==Action::toggle) { open_=!open_;details_=false;detail_line_=0;return true; }
        if(!open_) return false;
        if(a==Action::back) { if(details_)details_=false;else open_=false;detail_line_=0;return true; }
        if(a==Action::details) { if(item()){details_=!details_;detail_line_=0;}return true; }
        if(!item()) return true;
        auto& i=details_?detail_line_:index_;
        const auto last=details_?last_detail:book_->rows.size()-1;
        i=std::min(i,last);step=std::max<std::size_t>(1,step);
        switch(a) {
            case Action::previous: if(i)--i;break;
            case Action::next: if(i<last)++i;break;
            case Action::page_up: i-=std::min(i,step);break;
            case Action::page_down: i+=std::min(last-i,step);break;
            case Action::first: i=0;break;
            case Action::last: i=last;break;
            default: break;
        }
        return true;
    }
};
// u8 literals are UTF-8 on C++17 and C++20. This file carries a UTF-8 BOM
// so localized copy also builds correctly with the default Windows code page.
template<class T> inline const char* tr(bool ru,const char* en,const T* translated) {
    return ru?reinterpret_cast<const char*>(translated):en;
}
inline const char* phase(QuestPhase p,bool ru) {
    switch(p){
        case QuestPhase::active:return tr(ru,"active",u8"активно");
        case QuestPhase::completed:return tr(ru,"completed",u8"выполнено");
        case QuestPhase::failed:return tr(ru,"failed",u8"провалено");
    }
    return "?";
}
enum class Ink { heading,meta,task,objective,focus,detail,warning,hint };
struct Line { std::string text; Ink ink; };
struct Page { std::vector<Line> lines; std::size_t nav_step=1,detail_last=0; };
// Scalar-correct wrapping of already localized wire text. The dialogue helper's
// default 256-byte cap fits its own feed, but must not silently cut a journal description.
template<class Width> std::vector<std::string> wrap(std::string_view input,float pixels,Width measure) {
    auto safe=dialogue_view::wire(input,384);
    std::vector<std::string> lines;
    for(std::size_t p=0;p<safe.size();) {
        auto rest=std::string_view(safe).substr(p);
        if(measure(rest)<=pixels){lines.emplace_back(rest);break;}
        std::size_t word=0,fit=0,nextcut=0;float width=0;
        while(nextcut<rest.size()){
            dialogue_view::Rune cp=0;auto n=dialogue_view::next(rest,nextcut,cp);if(!n)break;
            if(cp==' '&&fit)word=nextcut;
            width+=measure(rest.substr(nextcut,n));
            if(width>pixels)break;
            fit=nextcut+n;nextcut+=n;
        }
        if(!fit)break; // even one glyph cannot fit
        const auto take=word && word<=fit?word:fit;
        lines.emplace_back(rest.substr(0,take));p+=take;while(p<safe.size()&&safe[p]==' ')++p;
    }
    return lines;
}
// Convert *already sanitized* display runs without trimming a measured space,
// truncating at the feed limit, or exposing an engine action marker.
inline std::string font_bytes(std::string_view text,bool multibyte,bool russian) {
    std::string out;dialogue_view::Rune cp=0;
    for(std::size_t p=0;p<text.size();) {
        auto n=dialogue_view::next(text,p,cp);if(!n){cp='?';n=1;}p+=n;
        if(cp<32||cp==127)cp=' ';
        if(multibyte){if(!dialogue_view::append(out,cp<=0xffff?cp:'?',768))break;}
        else out.push_back(dialogue_view::legacy(cp,russian));
    }
    return out;
}
template<class Width> std::string fit(std::string_view text,float pixels,Width measure) {
    auto safe=dialogue_view::wire(text,384);
    if(measure(safe)<=pixels)return safe;
    const auto dots=measure("...");if(dots>pixels)return {};
    float w=dots;std::size_t p=0;
    while(p<safe.size()){
        dialogue_view::Rune cp=0;auto n=dialogue_view::next(safe,p,cp);if(!n)break;
        w+=measure(std::string_view(safe).substr(p,n));if(w>pixels)break;p+=n;
    }
    safe.resize(p);safe+="...";return safe;
}
template<class Width> Page page(const Model& m,bool ru,float pixels,std::size_t slots,Width measure) {
    Page out;if(!m.open()||slots<1||pixels<=0)return out;
    auto put=[&](std::string text,Ink ink){
        if(out.lines.size()>=slots)return;
        out.lines.push_back({fit(text,pixels,measure),ink});
    };
    auto host=tr(ru,"HOST JOURNAL",u8"ЖУРНАЛ ХОСТА");
    auto ro=tr(ru,"Read-only",u8"Только чтение");
    put(host+std::string("   /   ")+ro,Ink::heading);
    const auto* book=m.book();
    if(!book||!book->revision) {
        put(tr(ru,"Waiting for the host journal...",u8"Ожидание журнала хоста..."),Ink::meta);
        put(tr(ru,"Esc: close",u8"Esc: закрыть"),Ink::hint);return out;
    }
    if(book->omitted) put(std::to_string(book->omitted)+tr(ru," more tasks omitted (journal limit)",u8" заданий не показано (лимит журнала)"),Ink::warning);
    const auto* row=m.item();
    if(!row){put(tr(ru,"No tasks recorded.",u8"Заданий пока нет."),Ink::meta);put(tr(ru,"Esc: close",u8"Esc: закрыть"),Ink::hint);return out;}
    const auto& rows=book->rows;const auto i=m.index();
    auto title=[&](const JournalRow& r){
        auto t=dialogue_view::wire(r.title,192);
        if(!r.objective)return t.empty()?std::string(tr(ru,"Untitled task",u8"Без названия")):t;
        std::string code=tr(ru,"Objective ",u8"Цель ");code+=std::to_string(r.objective);
        return t.empty()?code:code+": "+t;
    };
    auto number=std::to_string(i+1)+" / "+std::to_string(rows.size());
    if(m.detailed()) {
        put(number+"   |   "+phase(row->phase,ru)+(row->selected?tr(ru,"   |   Host tracked",u8"   |   Хост отслеживает"):""),Ink::meta);
        std::vector<std::string> body=wrap(title(*row),pixels,measure);
        if(row->objective) {
            std::size_t r=i;while(r&&rows[r].objective&&rows[r-1].key==row->key)--r;
            if(!rows[r].objective){
                auto context=wrap(std::string(tr(ru,"Task: ",u8"Задание: "))+title(rows[r]),pixels,measure);
                body.insert(body.end(),context.begin(),context.end());
            }
        }
        auto description=wrap(row->description,pixels,measure);
        if(description.empty())description=wrap(tr(ru,"No description.",u8"Нет описания."),pixels,measure);
        body.insert(body.end(),description.begin(),description.end());
        out.nav_step=std::max<std::size_t>(1,slots>out.lines.size()+1?slots-out.lines.size()-1:1);
        out.detail_last=body.size()>out.nav_step?body.size()-out.nav_step:0;
        auto first=std::min(m.line(),out.detail_last);
        for(auto j=first;j<body.size()&&j-first<out.nav_step;++j)put(std::move(body[j]),Ink::detail);
        put(tr(ru,"Up/Down: scroll   Esc: back",u8"Вверх/вниз: прокрутка   Esc: назад"),Ink::hint);
        return out;
    }
    put(number+tr(ru,"   |   * host tracked",u8"   |   * хост отслеживает"),Ink::meta);
    // Keep room for the description and two short help lines at 800x600 and above.
    auto avail=slots>out.lines.size()?slots-out.lines.size():0;
    const auto reserve=avail>=7?4u:avail>=4?2u:avail>=2?1u:0u;
    out.nav_step=std::clamp<std::size_t>(avail>reserve?avail-reserve:1,1,12);
    const auto first=(i/out.nav_step)*out.nav_step;
    for(auto j=first;j<rows.size()&&j-first<out.nav_step;++j){
        const auto& r=rows[j];std::string p=j==i?"> ":"  ";p+=r.selected?"* ":"";
        if(r.objective)p+="  ";
        p+="[";p+=phase(r.phase,ru);p+="] ";
        put(p+title(r),j==i?Ink::focus:r.objective?Ink::objective:Ink::task);
    }
    if(reserve>=4){
        put(tr(ru,"FIELD NOTES",u8"ЗАМЕТКИ"),Ink::meta);
        put(row->description.empty()?std::string(tr(ru,"No description.",u8"Нет описания.")):row->description,Ink::detail);
    }
    if(reserve>=2)put(tr(ru,"Up/Down: select   PgUp/PgDn: page",u8"Вверх/вниз: выбор   PgUp/PgDn: страница"),Ink::hint);
    put(tr(ru,"Enter: details   Esc: close",u8"Enter: подробнее   Esc: закрыть"),Ink::hint);
    return out;
}
}
