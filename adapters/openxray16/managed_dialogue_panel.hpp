#pragma once
#include "oxrmp/native_guest_dialogue.hpp"
#include "dialogue_input.hpp"
#include <array>
#include <deque>
namespace oxrmp::managed_dialogue_panel {
namespace nd=native_guest_dialogue;
struct Intent{nd::Verb verb;std::uint64_t token{};std::uint8_t row{};};
class Panel final{
    std::optional<nd::Outcome> view_;std::optional<Intent> input_;
    std::array<bool,10> down_{};std::uint64_t painted_token_{};std::size_t painted_rows_{}; // E=0, 1..8 replies, Esc=9
    dialogue_input::Frame painted_frame_{};
    struct Line{nd::Event event;std::uint64_t received{};};
    std::deque<Line> lines_;
public:
    bool ready()const noexcept{return bool(view_);}
    bool active()const noexcept{return view_&&nd::has_offer(view_->status);}
    const std::optional<nd::Outcome>& view()const noexcept{return view_;}
    const auto& lines()const noexcept{return lines_;}
    void blur()noexcept{down_={};input_.reset();painted_token_=0;painted_rows_=0;painted_frame_={};}
    void clear()noexcept{view_.reset();blur();lines_.clear();}
    void update(std::optional<nd::Outcome> next,std::vector<nd::Event> events,std::uint64_t now){
        if(!next||!nd::valid(*next)){view_.reset();input_.reset();painted(0,0,{});lines_.clear();return;}
        if(!view_||!(*view_==*next)){input_.reset();painted_token_=0;painted_rows_=0;painted_frame_={};}
        view_=std::move(next);
        while(!lines_.empty()&&(now<lines_.front().received||now-lines_.front().received>=9500))lines_.pop_front();
        for(auto& event:events)if(nd::valid(event)){if(lines_.size()>=3)lines_.pop_front();lines_.push_back({std::move(event),now});}
    }
    void painted(std::uint64_t token,std::size_t rows,dialogue_input::Frame frame)noexcept{painted_token_=token;painted_rows_=rows;painted_frame_=frame;}
    void key(unsigned key,bool pressed,const dialogue_input::Frame& frame)noexcept{
        if(key>=down_.size())return;
        if(!pressed){down_[key]=false;return;}
        if(down_[key])return;
        down_[key]=true;if(!ready()||view_->status==nd::Status::recovery||input_)return;
        if(!key&&!active())input_=Intent{nd::Verb::begin,0,0};
        else if(key==9&&active())input_=Intent{nd::Verb::cancel,view_->token,0};
        else if(key>=1&&key<=8&&active()&&key<=view_->options.size()&&painted_token_==view_->token&&key<=painted_rows_&&painted_frame_.fresh(frame,true))input_=Intent{nd::Verb::choose,view_->token,static_cast<std::uint8_t>(key-1)};
    }
    std::optional<Intent> take()noexcept{
        auto request=input_;input_.reset();if(!request||!ready()||view_->status==nd::Status::recovery)return {};
        if(request->verb==nd::Verb::begin)return active()?std::nullopt:request;
        return active()&&request->token==view_->token&&request->row<view_->options.size()?request:std::nullopt;
    }
};
}
