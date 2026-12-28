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
    std::array<bool,12> down_{};std::uint64_t painted_token_{};std::size_t painted_rows_{},painted_first_{},first_{}; // E=0, 1..8 original replies, Esc=9, page keys=10/11
    dialogue_input::Frame painted_frame_{};
    struct Line{nd::Event event;std::uint64_t received{};};
    std::deque<Line> lines_;
    std::optional<native_guest_role::LocalSource> owner_;
    std::optional<native_guest_role::Frame> role_;
    std::uint32_t last_event_{};
    bool owner_live()const noexcept{return owner_&&owner_->alive()&&role_.has_value();}
public:
    static constexpr unsigned previous_page_key=10,next_page_key=11;
    bool ready()const noexcept{return owner_live()&&bool(view_);}
    bool active()const noexcept{return ready()&&nd::has_offer(view_->status);}
    bool has_speech()const noexcept{return owner_live()&&!lines_.empty();}
    const std::optional<nd::Outcome>& view()const noexcept{return view_;}
    const auto& lines()const noexcept{return lines_;}
    void blur()noexcept{down_={};input_.reset();painted_token_=0;painted_rows_=painted_first_=first_=0;painted_frame_={};}
    void clear()noexcept{view_.reset();blur();lines_.clear();owner_.reset();role_.reset();last_event_=0;}
    void update(const native_guest_role::LocalSource& owner,const native_guest_role::Frame& role,
                std::optional<nd::Outcome> next,std::vector<nd::Event> events,std::uint64_t now){
        namespace nr=native_guest_role;
        if(!owner.alive()){clear();return;}
        if(!nr::valid(role)||role.op!=nr::Op::grant){clear();return;}
        if(!owner_||!owner_->same(owner)||!role_||!nr::same_owner(role_->scope,role.scope)||role_->solved.role!=role.solved.role){
            // Preserve physical press edges through a role replacement; only
            // the actual old speech, option and pending input are withdrawn.
            view_.reset();input_.reset();painted(0,0,{});first_=0;lines_.clear();last_event_=0;
            owner_=owner;role_=role;
        }else if(!nr::follows(role_->scope,role.scope)||role.sequence<role_->sequence||role.solved.step<role_->solved.step){
            clear();return;
        }else role_=role;
        while(!lines_.empty()&&(now<lines_.front().received||now-lines_.front().received>=9500))lines_.pop_front();
        // An accepted event is presentation, not an offer. The exact current
        // native owner can display it even while the reply/offer image is
        // missing. It cannot grant an input or extend an old event lifetime.
        for(auto& event:events)if(nd::valid(event)&&event.sequence>last_event_&&nr::follows(event.ack.scope,role.scope)&&
            event.ack.solved.role==role.solved.role&&event.ack.solved.step<=role.solved.step){
            last_event_=event.sequence;
            if(lines_.size()>=3)lines_.pop_front();lines_.push_back({std::move(event),now});
        }
        if(!next||!nd::valid(*next)){view_.reset();input_.reset();painted(0,0,{});first_=0;return;}
        if(!view_||!(*view_==*next)){
            if(!view_||view_->token!=next->token||view_->options!=next->options)first_=0;
            input_.reset();painted_token_=0;painted_rows_=painted_first_=0;painted_frame_={};
        }
        view_=std::move(next);
    }
    // Clamp a retained scroll anchor to the current viewport capacity. A
    // resize that can hold every option restores the first original row.
    std::size_t first(std::size_t capacity)const noexcept{
        if(!active()||!capacity)return 0;
        const auto count=view_->options.size();
        return std::min(first_,count-std::min(count,capacity));
    }
    void painted(std::uint64_t token,std::size_t rows,dialogue_input::Frame frame,std::size_t first=0)noexcept{
        painted_token_=0;painted_rows_=painted_first_=0;painted_frame_={};
        if(!token||!rows||!active()||view_->token!=token||first>=view_->options.size()||rows>view_->options.size()-first)return;
        painted_token_=token;painted_rows_=rows;painted_first_=first_=first;painted_frame_=frame;
    }
    void key(unsigned key,bool pressed,const dialogue_input::Frame& frame)noexcept{
        if(key>=down_.size())return;
        if(!pressed){down_[key]=false;return;}
        if(down_[key])return;
        down_[key]=true;if(!ready()||view_->status==nd::Status::recovery||input_)return;
        if(!key&&!active())input_=Intent{nd::Verb::begin,0,0};
        else if(key==9&&active())input_=Intent{nd::Verb::cancel,view_->token,0};
        else if((key==previous_page_key||key==next_page_key)&&active()){
            // Local list scrolling only: never form an Intent or send a
            // request. Scroll one original row and immediately revoke the
            // old painted receipt until the new selection is drawn.
            if(painted_token_!=view_->token||!painted_rows_||!painted_frame_.fresh(frame,true))return;
            const auto prior=first_;
            if(key==previous_page_key&&first_)--first_;
            else if(key==next_page_key&&painted_first_+painted_rows_<view_->options.size())++first_;
            if(first_!=prior)painted(0,0,{});
        }
        else if(key>=1&&key<=8&&active()&&key<=view_->options.size()&&painted_token_==view_->token&&
                key>painted_first_&&key-painted_first_<=painted_rows_&&painted_frame_.fresh(frame,true))
            input_=Intent{nd::Verb::choose,view_->token,static_cast<std::uint8_t>(key-1)};
    }
    std::optional<Intent> take()noexcept{
        auto request=input_;input_.reset();if(!request||!ready()||view_->status==nd::Status::recovery)return {};
        if(request->verb==nd::Verb::begin)return active()?std::nullopt:request;
        return active()&&request->token==view_->token&&request->row<view_->options.size()?request:std::nullopt;
    }
};
}
