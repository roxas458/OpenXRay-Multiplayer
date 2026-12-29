#pragma once
#include "oxrmp/remote_native_bag.hpp"
#include "oxrmp/remote_bag_action.hpp"
#include "oxrmp/remote_native_gift.hpp"
#include "oxrmp/remote_native_party.hpp"
#include "xrEngine/xr_input.h"
#include "observer_action_display.hpp"
#include "managed_action_panel.hpp"
#include "ui/UIInventoryUtilities.h"
#include "xrUICore/Static/UIStatic.h"
#include "xrEngine/StringTable/StringTable.h"
#include "xrEngine/xr_level_controller.h"
#include "remote_inventory_grid.hpp"
#include <charconv>
#include <string_view>
// This adapter may be integrated independently of the V10 carrier commit.
// Enable original generic weapon presentation only when the closed catalog
// and corresponding personal row schema are actually present.
#if __has_include("oxrmp/native_weapon_catalog.hpp")
#include "oxrmp/native_weapon_catalog.hpp"
#define OXRMP_PRIVATE_BAG_WEAPON_DISPLAY_PRESENT 1
#endif

// Presentation-only first native private bag reader. The prepared remote
// scene does not run CUIActorMenu with a live stock inventory owner. Do NOT
// copy actor0 inventory or give UI a fabricated CInventoryItem pointer.
// Draw original installed equipment atlas icons and names, not altered
// icons/assets/stats. The exact ordinary consumable context action now submits a typed
// owner request. Stock CUIActorMenu mutation remains untouched.
namespace oxrmp::remote_bag_display {
inline const char* section(personal::Kind kind)noexcept{
    switch(kind){
    case personal::Kind::medkit:return "medkit";case personal::Kind::bandage:return "bandage";
    case personal::Kind::antirad:return "antirad";case personal::Kind::bread:return "bread";
    case personal::Kind::sausage:return "kolbasa";case personal::Kind::tin:return "conserva";
    case personal::Kind::pm:return "wpn_pm";case personal::Kind::ammo9x18:return "ammo_9x18_fmj";
    case personal::Kind::jacket:return "novice_outfit";case personal::Kind::echo:return "detector_simple";
    case personal::Kind::medusa:return "af_medusa";
    }
    return nullptr;
}
inline std::string_view trim(std::string_view text)noexcept{
    constexpr auto whitespace=" \t\r\n";
    const auto first=text.find_first_not_of(whitespace);
    if(first==std::string_view::npos)return {};
    return text.substr(first,text.find_last_not_of(whitespace)-first+1);
}
inline std::optional<std::string_view> installed_value(const char* sect,const char* key){
    if(!pSettings||!sect||!pSettings->section_exist(sect)||!pSettings->line_exist(sect,key))return {};
    const auto* raw=pSettings->r_string(sect,key);if(!raw)return {};
    const auto value=trim(raw);return value.empty()?std::nullopt:std::optional<std::string_view>{value};
}
inline std::optional<u32> installed_number(const char* sect,const char* key){
    const auto text=installed_value(sect,key);if(!text)return {};
    u32 value{};const auto result=std::from_chars(text->data(),text->data()+text->size(),value);
    return result.ec==std::errc{}&&result.ptr==text->data()+text->size()?std::optional<u32>{value}:std::nullopt;
}
inline bool listed_ammo(std::string_view names,std::string_view wanted)noexcept{
    for(;;){
        const auto comma=names.find(',');
        if(trim(names.substr(0,comma))==wanted)return true;
        if(comma==std::string_view::npos)return false;
        names.remove_prefix(comma+1);
    }
}
#if defined(OXRMP_PRIVATE_BAG_WEAPON_DISPLAY_PRESENT)
// Original CoP stock LTX factory aliases for the closed value catalog.
// These are configuration identifiers, not copied balance values or data.
inline std::string_view stock_family(native_weapon::Family family)noexcept{
    using F=native_weapon::Family;
    switch(family){
    case F::pistol:return "WP_PM";case F::hpsa:return "WP_HPSA";case F::magazined:return "WP_LR300";
    case F::ak74:return "WP_AK74";case F::groza:return "WP_GROZA";case F::val:return "WP_VAL";
    case F::bm16:return "WP_BM16";case F::shotgun:return "WP_ASHTG";case F::svd:return "WP_SVD";
    case F::svu:return "WP_SVU";case F::rg6:return "WP_RG6";case F::rpg7:return "WP_RPG7";
    default:return {};
    }
}
inline const char* original_weapon_section(const personal::Item& row){
    namespace nw=native_weapon;
    if(row.kind!=personal::Kind::weapon||!row.native_weapon||!nw::valid(*row.native_weapon)||
       !personal::condition_value(row)||row.count!=1||row.rounds>personal::magazine_capacity(row))return nullptr;
    const auto& actual=*row.native_weapon;const auto* catalog=nw::find(actual.section);
    const auto* ammo=nw::ammo_section(actual.ammo);
    if(!catalog||catalog->family!=actual.family||!ammo)return nullptr;
    // Independently inspect the guest's INSTALLED original weapon config.
    // Unknown/modded class/slot/cartridge family/capacity never substitutes
    // a PM icon or uses an untrusted text section. No native object created.
    const auto cls=installed_value(catalog->name,"class");const auto family=stock_family(actual.family);
    const auto slot=installed_number(catalog->name,"slot"),capacity=installed_number(catalog->name,"ammo_mag_size");
    const auto ammo_class=installed_value(catalog->name,"ammo_class");
    if(!cls||family.empty()||*cls!=family||!slot||*slot!=std::uint8_t(actual.slot)||
       !capacity||*capacity!=actual.capacity||!ammo_class||!listed_ammo(*ammo_class,ammo))return nullptr;
    // Preserve exactly observed attachable flags. Integrated/permanent
    // attachments belong to their original base icon and are not invented
    // as separate addon objects. If installed addon capability disagrees,
    // withhold the local icon rather than guessing another attachment.
    struct Check{std::uint8_t bit;const char* key;};
    constexpr Check checks[]={{1,"scope_status"},{2,"grenade_launcher_status"},{4,"silencer_status"}};
    for(const auto& check:checks)if(actual.addons&check.bit){
        const auto status=installed_number(catalog->name,check.key);
        if(!status||*status!=2u)return nullptr;
    }
    return catalog->name;
}
#endif
inline const char* original_section(const personal::Item& row){
#if defined(OXRMP_PRIVATE_BAG_WEAPON_DISPLAY_PRESENT)
    if(row.kind==personal::Kind::weapon)return original_weapon_section(row);
#endif
    if(row.kind==personal::Kind::ammo){
        if(!row.native_ammo||!native_weapon::private_cartridge_index(*row.native_ammo))return nullptr;
        const auto* sect=native_weapon::ammo_section(*row.native_ammo);if(!sect)return nullptr;
        const auto cls=installed_value(sect,"class");const auto count=installed_number(sect,"box_size");
        return cls&&(*cls=="AMMO_S"||*cls=="AMMO")&&count&&row.count<=*count?sect:nullptr;
    }
    if(row.native_outfit)return row.kind==personal::Kind::jacket&&*row.native_outfit==personal::OutfitSection::sunrise?"stalker_outfit":nullptr;
    return section(row.kind);
}
inline unsigned loaded_capacity(const personal::Item& row)noexcept{
#if defined(OXRMP_PRIVATE_BAG_WEAPON_DISPLAY_PRESENT)
    return personal::magazine_capacity(row);
#else
    return row.kind==personal::Kind::pm?8u:0u;
#endif
}
inline std::optional<Frect> icon_rect(const char* sect){
    const auto x=installed_number(sect,"inv_grid_x"),y=installed_number(sect,"inv_grid_y"),
        w=installed_number(sect,"inv_grid_width"),h=installed_number(sect,"inv_grid_height");
    if(!x||!y||!w||!h||*x>=128||*y>=128||!*w||!*h||*w>16||*h>16||*x+*w>128||*y+*h>128)return {};
    Frect rect;rect.set(50.f*(*x),50.f*(*y),50.f*(*x+*w),50.f*(*y+*h));return rect; // stock atlas cell size
}
class Page final{
    struct Painted{
        struct Item{Frect cell;std::uint16_t logical;};
        struct Option{Frect cell;remote_native_gift::Target target;};
        struct Local{Frect cell;remote_bag_action::Verb verb;std::optional<native_repair::Quote> repair{};};
        std::vector<Item> items;std::vector<Option> options;std::vector<Local> actions;
        std::uint64_t edition{},serial{};std::uint16_t context{};std::size_t page{};u32 frame{},width{},height{};
        void clear()noexcept{items.clear();options.clear();actions.clear();edition=serial=context=0;}
        void stamp(const remote_native_bag::View& view,std::size_t p,std::uint16_t selected)noexcept{
            edition=view.edition;serial=view.serial;page=p;context=selected;frame=Device.dwFrame;width=Device.dwWidth;height=Device.dwHeight;
        }
        std::optional<std::uint16_t> item_at(float x,float y)const{
            for(const auto& item:items)if(remote_inventory_grid::contains(item.cell,x,y))return item.logical;return {};
        }
        std::optional<remote_native_gift::Target> target_at(float x,float y)const{
            for(const auto& item:options)if(remote_inventory_grid::contains(item.cell,x,y))return item.target;return {};
        }
        std::optional<Local> local_at(float x,float y)const{
            for(const auto& item:actions)if(remote_inventory_grid::contains(item.cell,x,y))return item;return {};
        }
    } painted_;
    remote_inventory_grid::Frame stock_;
    bool shown_{};
    std::size_t page_{},page_count_{1};
    std::optional<remote_native_bag::View> view_;
    static constexpr std::size_t page_size=8;
    std::vector<remote_native_gift::Target> targets_,offered_;
    std::optional<remote_native_gift::Choice> intent_;
    std::optional<native_guest_action::Outcome> action_view_;
    std::vector<remote_bag_action::Verb> local_options_;
    std::optional<remote_bag_action::Choice> local_intent_;
    std::optional<remote_bag_action::Ticket> local_ticket_;
    std::optional<native_guest_action::Status> local_result_;
    std::uint64_t context_edition_{};
    std::uint16_t logical_{};
    float cursor_x_=220.f,cursor_y_=185.f;
    bool waiting_{},local_refused_{};
    remote_native_gift::Status result_{};
    void clear_context()noexcept{offered_.clear();local_options_.clear();logical_=0;context_edition_=0;}
    bool gift_blocked()const noexcept{using S=native_guest_action::Status;return waiting_||result_==remote_native_gift::Status::recovery||local_ticket_||local_result_==S::recovery||
        (action_view_&&(action_view_->status==S::waiting||action_view_->status==S::pending||action_view_->status==S::recovery));}
    bool painted_current()const noexcept{return shown_&&view_&&painted_.edition==view_->edition&&painted_.serial&&painted_.page==page_&&
        painted_.width==Device.dwWidth&&painted_.height==Device.dwHeight&&u32(Device.dwFrame-painted_.frame)<=1;}
    // Never turn a display cell into a native item pointer. Real OH logical
    // identities remain scoped to the exact painted edition and signed serial.
    bool draw_stock_grid(const remote_inventory_grid::Layout& l,CGameFont* font,float sx,float sy,bool ru){
        namespace grid=remote_inventory_grid;
        const auto& image=view_->image;grid::Pack pack;
        struct Row {const personal::Item* item;Frect source,dest;std::optional<grid::Cell> cell;};
        std::vector<Row> rows;rows.reserve(image.rows.size());
        CUIStatic icon("OXRMP original stock grid item");const auto& shader=InventoryUtilities::GetEquipmentIconsShader();Fvector2 size{};
        if(!shader||!shader->inited()||!shader->GetBaseTextureResolution(size)||!std::isfinite(size.x)||!std::isfinite(size.y))return false;
        for(const auto& item:image.rows){
            const auto* sect=original_section(item);const auto crop=icon_rect(sect);
            if(!crop||crop->x2>size.x||crop->y2>size.y)return false;
            const auto w=installed_number(sect,"inv_grid_width"),h=installed_number(sect,"inv_grid_height");if(!w||!h)return false;
            Frect dest{};std::optional<grid::Cell> cell;
            if(item.id==image.outfit)dest=l.outfit;
            else if(item.id==image.detector)dest=l.detector;
            else if(item.id==image.belt)dest=grid::rect(l.belt.x1,l.belt.y1,l.cell_x,l.cell_y);
            else if(item.id==image.hand){const auto slot=installed_number(sect,"slot");if(!slot||(*slot!=1&&*slot!=2))return false;dest=*slot==1?l.pistol:l.primary;}
            else {cell=pack.add(*w,*h);if(!cell)return false;dest=grid::rect(l.bag.x1+cell->x*l.cell_x,l.bag.y1+cell->y*l.cell_y,cell->w*l.cell_x,cell->h*l.cell_y);}
            rows.push_back({&item,*crop,dest,cell});
        }
        page_count_=pack.pages();page_=(std::min)(page_,page_count_-1);icon.SetShader(shader);icon.SetStretchTexture(true);icon.TextureOn();
        const personal::Item* hovered=nullptr;
        for(const auto& row:rows){
            if(row.cell&&row.cell->page!=page_)continue;
            const auto& cell=row.dest;const auto& item=*row.item;const auto& src=row.source;
            const float scale=(std::min)(cell.width()/src.width(),cell.height()/src.height());
            const auto actual=grid::rect(cell.x1+(cell.width()-src.width()*scale)*.5f,cell.y1+(cell.height()-src.height()*scale)*.5f,src.width()*scale,src.height()*scale);
            icon.SetTextureRect(src);icon.SetWndPos(Fvector2().set(actual.x1,actual.y1));icon.SetWndSize(Fvector2().set(actual.width(),actual.height()));icon.DrawTexture();
            painted_.items.push_back({row.cell?cell:actual,item.id});
            if(item.count>1)font->Out((cell.x1+2.f)*sx,(cell.y2-16.f)*sy,"%u",unsigned(item.count));
            if(grid::contains(row.cell?cell:actual,cursor_x_,cursor_y_)||item.id==logical_)hovered=&item;
        }
        if(hovered){
            const auto* sect=original_section(*hovered);const float x=l.info.x1+12.f;
            if(sect&&pSettings->line_exist(sect,"inv_name")){const auto local=StringTable().translate(pSettings->r_string(sect,"inv_name"));if(local.c_str())font->Out(x*sx,150.f*sy,"%s",local.c_str());}
            if(hovered->condition_bits)font->Out(x*sx,183.f*sy,"%u%%",unsigned((hovered->condition+5u)/10u));
            if(const auto capacity=loaded_capacity(*hovered))font->Out(x*sx,212.f*sy,"%u/%u",unsigned(hovered->rounds),capacity);
            const auto text=journal_view::font_bytes(journal_view::tr(ru,"Right-click: actions",u8"ПКМ: действия"),font->IsMultibyte(),ru);
            if(remote_native_gift::selectable(image,hovered->id)||(action_view_&&!remote_bag_action::choices(image,*action_view_,hovered->id).empty()))font->Out(x*sx,245.f*sy,"%s",text.c_str());
        }
        return true;
    }

public:
    bool visible()const noexcept{return shown_;}
    void close()noexcept{shown_=false;page_=0;page_count_=1;view_.reset();painted_.clear();stock_.clear();clear_context();targets_.clear();intent_.reset();action_view_.reset();local_intent_.reset();local_ticket_.reset();local_result_.reset();waiting_=local_refused_=false;result_={};}
    void suspend()noexcept{view_.reset();painted_.clear();} // retain page index across a normal fresh readback
    void update(std::optional<remote_native_bag::View> view){
        if(!shown_){view_.reset();painted_.clear();return;}
        stock_.prepare();
        if(!view||!remote_native_bag::valid(view->image)){view_.reset();page_=0;page_count_=1;painted_.clear();clear_context();return;}
        if(context_edition_&&context_edition_!=view->edition)clear_context();
        view_=std::move(view);
    }
    void update_targets(const std::shared_ptr<const remote_live_scene::PartyProjection>& party,const corpse_pose::Position& own,
            const std::optional<npc_scene::HostImage>& host={}){
        targets_.clear();if(!shown_)return;
        if(host&&npc_scene::valid_host(host->actor)&&corpse_pose::distance_cm2(own,host->actor.cm)<=40000u)
            targets_.push_back({1,0,0}); // canonical actor0 singleton, never a peer/native object ID
        if(!party||!party->poses)return;
        // Already signed complete actual native other-role pose census. Only
        // display nearby rows; authoritative host repeats native reach.
        for(const auto& row:party->poses->frame.rows){
            const auto stamp=party->stamps.find(row.visual);if(stamp==party->stamps.end()||corpse_pose::distance_cm2(own,row.cm)>40000u)continue;
            const auto& t=stamp->second;remote_native_gift::Target target{t.slot,t.birth,t.role};
            if(remote_native_gift::valid(target))targets_.push_back(target);
        }
        std::sort(targets_.begin(),targets_.end(),[](const auto& a,const auto& b){return a.slot<b.slot;});
    }
    void move(int x,int y)noexcept{
        if(!shown_||!Device.dwWidth||!Device.dwHeight)return;
        cursor_x_=std::clamp(cursor_x_+float(x)*UI_BASE_WIDTH/Device.dwWidth,0.f,UI_BASE_WIDTH-1.f);
        cursor_y_=std::clamp(cursor_y_+float(y)*UI_BASE_HEIGHT/Device.dwHeight,0.f,UI_BASE_HEIGHT-1.f);
    }
    void mouse(int key){
        if(!shown_||!painted_current()||gift_blocked()||intent_||local_intent_)return;
        if(key==MOUSE_2){
            clear_context();const auto selected=painted_.item_at(cursor_x_,cursor_y_);
            if(!selected)return;
            if(action_view_)local_options_=remote_bag_action::choices(view_->image,*action_view_,*selected);
            if(remote_native_gift::selectable(view_->image,*selected))
                for(const auto& target:targets_)if(remote_native_gift::selectable_for(view_->image,*selected,target))offered_.push_back(target);
            if(offered_.empty()&&local_options_.empty())return;logical_=*selected;context_edition_=painted_.edition;
            // A second click must wait until the new options actually render.
            painted_.options.clear();painted_.actions.clear();painted_.context=0;return;
        }
        if(key!=MOUSE_1||!logical_||!view_||painted_.context!=logical_||context_edition_!=painted_.edition)return;
        const auto serial=painted_.serial;
        if(const auto selected=painted_.local_at(cursor_x_,cursor_y_)){
            const remote_bag_action::Choice action{serial,context_edition_,logical_,selected->verb,selected->repair};
            if(action_view_&&std::find(local_options_.begin(),local_options_.end(),selected->verb)!=local_options_.end()&&remote_bag_action::allowed(action,*view_,*action_view_))local_intent_=action;
            clear_context();painted_.options.clear();painted_.actions.clear();return;
        }
        const auto target=painted_.target_at(cursor_x_,cursor_y_);
        if(!target||std::find(offered_.begin(),offered_.end(),*target)==offered_.end()||
           std::find(targets_.begin(),targets_.end(),*target)==targets_.end()||
           !remote_native_gift::selectable_for(view_->image,logical_,*target)){clear_context();return;}
        intent_=remote_native_gift::Choice{serial,context_edition_,logical_,*target};clear_context();painted_.options.clear();painted_.actions.clear();
    }
    void inventory(std::optional<native_guest_action::Outcome> current){action_view_=std::move(current);}
    std::optional<remote_bag_action::Choice> take_local(){
        auto one=local_intent_;local_intent_.reset();if(!one||gift_blocked()||intent_)return {};
        if(!view_||!action_view_||!remote_bag_action::allowed(*one,*view_,*action_view_)){local_result_=native_guest_action::Status::denied;return {};}
        return one;
    }
    void local_submitted(std::optional<remote_bag_action::Ticket> ticket)noexcept{
        local_ticket_=ticket;result_={};local_refused_=false;if(ticket)local_result_.reset();else local_result_=native_guest_action::Status::denied;
    }
    std::optional<remote_bag_action::Ticket> local_ticket()const noexcept{return local_ticket_;}
    void local_response(std::optional<native_guest_action::Status> result)noexcept{
        using S=native_guest_action::Status;if(!local_ticket_||!result||*result==S::waiting||*result==S::pending)return;
        local_result_=*result;local_ticket_.reset();clear_context();
    }
    std::optional<remote_native_gift::Choice> take(){
        auto one=intent_;intent_.reset();if(gift_blocked())return {};if(!one)return {};
        if(!view_||one->edition!=view_->edition||
           !remote_native_gift::selectable_for(view_->image,one->logical,one->target)||
           std::find(targets_.begin(),targets_.end(),one->target)==targets_.end()){
            local_refused_=true;result_={};return {};
        }
        // Preserve the click's original signed serial even through an
        // unchanged read-only refresh. The endpoint must independently
        // prove the prior reply in this exact owner, not invent a basis.
        return one;
    }
    void submitted(bool sent)noexcept{local_result_.reset();waiting_=sent;local_refused_=!sent;result_={};}
    void response(std::optional<remote_native_gift::Status> status)noexcept{
        using S=remote_native_gift::Status;
        if(!status)return;
        // The socket, not this window, owns the unresolved native custody.
        if(*status==S::pending){waiting_=true;result_={};local_refused_=false;intent_.reset();clear_context();return;}
        if(*status==S::recovery){waiting_=false;result_=*status;local_refused_=false;intent_.reset();clear_context();return;}
        // Preserve a more recent local send failure rather than repainting
        // an unrelated earlier terminal result on each read-only frame.
        if((*status==S::applied||*status==S::denied)&&(waiting_||(!local_refused_&&result_==S::none))){
            waiting_=false;result_=*status;local_refused_=false;
        }
    }
    bool key(int key){
        if(IsBinded(kINVENTORY,key)){if(shown_)close();else{shown_=true;page_=0;}return true;}
        if(!shown_)return false;
        if(key==SDL_SCANCODE_ESCAPE){if(logical_){clear_context();return true;}close();return true;}
        if(key==SDL_SCANCODE_LEFT&&page_){--page_;clear_context();painted_.clear();}
        if(key==SDL_SCANCODE_RIGHT&&view_&&page_+1<page_count_){++page_;clear_context();painted_.clear();}
        return true;
    }
    void draw(CGameFont* font){
        painted_.clear();
        if(!shown_||!font||Device.dwWidth<640||Device.dwHeight<480)return;
        const bool ru=observer_action_display::russian(),multi=font->IsMultibyte();
        const auto old=font->GetColor();font->SetColor(0xffe6d9ba);
        auto line=[&](float x,float y,const std::string& value){
            const auto bytes=journal_view::font_bytes(value,multi,ru);font->Out(x,y,"%s",bytes.c_str());
        };
        // Original UI uses 1024x768 virtual coordinates for atlas widgets;
        // CGameFont takes the actual screen coordinates.
        const float sx=float(Device.dwWidth)/UI_BASE_WIDTH,sy=float(Device.dwHeight)/UI_BASE_HEIGHT;
        const auto layout=stock_.draw();
        line((layout?layout->info.x1+12.f:150.f)*sx,75.f*sy,journal_view::tr(ru,"Personal inventory (host readback)",u8"Личный инвентарь (данные хоста)"));
        auto receipt_line=[&](){
            using S=remote_native_gift::Status;
            if(local_ticket_)line(150.f*sx,729.f*sy,journal_view::tr(ru,"Waiting for item action receipt",u8"Ожидаем подтверждение действия с предметом"));
            else if(local_result_==native_guest_action::Status::applied)line(150.f*sx,729.f*sy,journal_view::tr(ru,"Item action confirmed",u8"Действие подтверждено"));
            else if(local_result_==native_guest_action::Status::recovery)line(150.f*sx,729.f*sy,journal_view::tr(ru,"Item action unresolved. Restore shared checkpoint",u8"Действие не подтверждено. Восстановите общее сохранение"));
            else if(local_result_==native_guest_action::Status::denied||local_result_==native_guest_action::Status::stale)line(150.f*sx,729.f*sy,journal_view::tr(ru,"Item action not confirmed",u8"Действие отклонено"));
            else if(waiting_)line(150.f*sx,729.f*sy,journal_view::tr(ru,"Waiting for host transfer receipt",u8"Ожидаем подтверждение передачи от хоста"));
            else if(result_==S::applied)line(150.f*sx,729.f*sy,journal_view::tr(ru,"Item transferred",u8"Предмет передан"));
            else if(result_==S::recovery)line(150.f*sx,729.f*sy,journal_view::tr(ru,"Transfer unresolved. Restore shared checkpoint",u8"Передача не подтверждена. Восстановите общее сохранение"));
            else if(result_==S::denied)line(150.f*sx,729.f*sy,journal_view::tr(ru,"Transfer refused; item not moved",u8"Передача отклонена; предмет не перемещён"));
            else if(local_refused_)line(150.f*sx,729.f*sy,journal_view::tr(ru,"Transfer not sent",u8"Запрос передачи не отправлен"));
            else if(action_view_&&action_view_->status==native_guest_action::Status::recovery)line(150.f*sx,729.f*sy,journal_view::tr(ru,"Shared checkpoint recovery required",u8"Требуется восстановление общего сохранения"));
            else if(action_view_&&(action_view_->status==native_guest_action::Status::waiting||action_view_->status==native_guest_action::Status::pending))line(150.f*sx,729.f*sy,journal_view::tr(ru,"Waiting for item action receipt",u8"Ожидаем подтверждение действия с предметом"));
            else if(!targets_.empty())line(150.f*sx,729.f*sy,journal_view::tr(ru,"Right-click a supported item to transfer",u8"ПКМ по доступному предмету: передать"));
        };
        if(!view_){line(150.f*sx,112.f*sy,journal_view::tr(ru,"Waiting for a complete inventory edition",u8"Ожидаем полный снимок инвентаря"));receipt_line();font->SetColor(old);return;}
        const auto& image=view_->image;const float weight=managed_wound::value(image.weight_bits);
        const auto money=std::to_string(image.money)+journal_view::tr(ru," RU",u8" руб.");
        const auto mass=std::to_string(std::uint32_t(weight*100.f+.5f)/100u)+"."+std::to_string(std::uint32_t(weight*100.f+.5f)%100u/10u)+
            journal_view::tr(ru," kg",u8" кг");
        const bool stock_grid=layout&&draw_stock_grid(*layout,font,sx,sy,ru);
        if(stock_grid){line(layout->money.x1*sx,layout->money.y1*sy,money);line(layout->weight.x1*sx,layout->weight.y1*sy,mass);}
        else line((layout?layout->info.x1+12.f:150.f)*sx,108.f*sy,money+"  |  "+mass);
        if(!stock_grid){painted_.items.clear();page_count_=std::max<std::size_t>(1,(image.rows.size()+page_size-1)/page_size);page_=(std::min)(page_,page_count_-1);
        const auto total=page_count_;
        CUIStatic icon("OXRMP native inventory icon");icon.SetShader(InventoryUtilities::GetEquipmentIconsShader());icon.SetStretchTexture(true);icon.TextureOn();
        for(std::size_t n=page_*page_size,j=0;n<image.rows.size()&&j<page_size;++n,++j){
            const auto& row=image.rows[n];const auto* sect=original_section(row);const float y=155.f+65.f*j;
            const auto rect=icon_rect(sect);
            if(rect){
                const float scale=(std::min)(104.f/rect->width(),48.f/rect->height());
                icon.SetTextureRect(*rect);icon.SetWndPos(Fvector2().set(150.f,y));
                icon.SetWndSize(Fvector2().set(rect->width()*scale,rect->height()*scale));icon.DrawTexture();
            }
            // Native installed localized inv_name; no script or native item
            // object constructed, no fake weight, cost, upgrade or tooltip.
            if(sect&&pSettings&&pSettings->section_exist(sect)&&pSettings->line_exist(sect,"inv_name")){
                const auto name=StringTable().translate(pSettings->r_string(sect,"inv_name"));
                if(name.c_str())font->Out(272.f*sx,(y+2.f)*sy,"%s",name.c_str());
            }else if(sect)font->Out(272.f*sx,(y+2.f)*sy,"%s",sect);
#if defined(OXRMP_PRIVATE_BAG_WEAPON_DISPLAY_PRESENT)
            else if(row.kind==personal::Kind::weapon)line(272.f*sx,(y+2.f)*sy,
                journal_view::tr(ru,"Weapon (local configuration unavailable)",u8"Оружие (нет локальной конфигурации)"));
#endif
            std::string details="x"+std::to_string(row.count);
            const auto capacity=loaded_capacity(row);
            if(capacity)details+=" | "+std::to_string(row.rounds)+"/"+std::to_string(capacity);
#if defined(OXRMP_PRIVATE_BAG_WEAPON_DISPLAY_PRESENT)
            if(row.kind==personal::Kind::weapon&&row.native_weapon&&native_weapon::valid(*row.native_weapon)){
                const auto& actual=*row.native_weapon;
                // The exact flags are read-only native values. Never guess
                // a silencer on another weapon, a scope model, firing mode,
                // or an ammo magazine capacity from a kind-only default.
                if(actual.misfire)details+=" | "+std::string(journal_view::tr(ru,"jammed",u8"осечка"));
                if(actual.addons&1u)details+=" | "+std::string(journal_view::tr(ru,"scope",u8"прицел"));
                if(actual.addons&2u)details+=" | "+std::string(journal_view::tr(ru,"launcher",u8"гранатомёт"));
                if(actual.addons&4u)details+=" | "+std::string(journal_view::tr(ru,"suppressor",u8"глушитель"));
            }
#endif
            if(row.condition_bits)details+=" | "+std::to_string((row.condition+5u)/10u)+"%";
            if(row.id==image.belt)details+=" | "+std::string(journal_view::tr(ru,"on belt",u8"на поясе"));
            if(row.id==image.hand||row.id==image.outfit||row.id==image.detector)
                details+=" | "+std::string(journal_view::tr(ru,"equipped",u8"экипировано"));
            line(272.f*sx,(y+29.f)*sy,details);
            painted_.items.push_back({remote_inventory_grid::rect(150.f,y,500.f,65.f),row.id});
        }
        if(image.rows.empty())line(150.f*sx,165.f*sy,journal_view::tr(ru,"Backpack empty",u8"Рюкзак пуст"));
        line(150.f*sx,695.f*sy,std::to_string(page_+1)+"/"+std::to_string(total?total:1)+
            journal_view::tr(ru,"  |  Left / Right: page   Esc: close",u8"  |  Влево / вправо: страница   Esc: закрыть"));
        }else{
            const float x=layout->bag.x1;line(x*sx,695.f*sy,std::to_string(page_+1)+"/"+std::to_string(page_count_)+journal_view::tr(ru,"  |  Left / Right",u8"  |  Влево / вправо"));
        }
        receipt_line();
        if(logical_&&view_&&view_->edition==context_edition_){
            font->SetColor(0xffb0e6cb);
            const auto group=std::find_if(view_->image.rows.begin(),view_->image.rows.end(),[&](const auto& row){return row.id==logical_;});
            const bool box=group!=view_->image.rows.end()&&personal::ammo_kind(group->kind);
            const bool stacked=group!=view_->image.rows.end()&&!box&&group->count>1;
            const float menu_x=stock_grid?layout->info.x1+10.f:675.f,menu_y=stock_grid?310.f:175.f,menu_w=stock_grid?layout->info.width()-20.f:325.f;
            unsigned item_options=0;
            if(action_view_)for(const auto verb:local_options_){
                const auto quote=native_guest_action::repair_verb(verb)?action_view_->repair_quote:std::nullopt;
                const remote_bag_action::Choice choice{view_->serial,view_->edition,logical_,verb,quote};if(!remote_bag_action::allowed(choice,*view_,*action_view_))continue;
                using V=native_guest_action::Verb;
                const auto repair_label=!quote||quote->provider==native_repair::Provider::cardan?journal_view::tr(ru,"Repair (Cardan): ",u8"Ремонт (Кардан): "):
                    quote->provider==native_repair::Provider::yar?journal_view::tr(ru,"Repair (Uncle Yar): ",u8"Ремонт (Дядька Яр): "):
                    journal_view::tr(ru,"Repair (radio operator): ",u8"Ремонт (связист): ");
                const std::string label=quote?std::string(repair_label)+std::to_string(quote->price)+journal_view::tr(ru," RU",u8" руб."):
                    native_guest_action::consume_verb(verb)||verb==V::use_medkit||verb==V::use_bandage?journal_view::tr(ru,"Use one",u8"Использовать"):
                    (remote_native_inventory::drop_supply(verb)||remote_native_inventory::drop_equipment(verb))?journal_view::tr(ru,"Drop one",u8"Выбросить 1 шт."):
                    verb==V::reload_pm?journal_view::tr(ru,"Reload",u8"Перезарядить"):
                    verb==V::holster_pm?journal_view::tr(ru,"Holster",u8"Убрать"):
                    verb==V::deactivate_jacket||verb==V::deactivate_echo||verb==V::unbelt_medusa?journal_view::tr(ru,"Unequip",u8"Снять"):
                    journal_view::tr(ru,"Equip",u8"Экипировать");
                const float y=menu_y+38.f*item_options++;line(menu_x*sx,y*sy,label);
                painted_.actions.push_back({remote_inventory_grid::rect(menu_x,y,menu_w,38.f),verb,quote});
            }
            for(std::size_t n=0;n<offered_.size();++n){
                if(std::find(targets_.begin(),targets_.end(),offered_[n])==targets_.end())continue;
                const auto host_label=stacked?journal_view::tr(ru,"Transfer one to host",u8"Передать 1 шт. хосту"):journal_view::tr(ru,"Transfer to host",u8"Передать хосту");
                const auto peer_label=box?journal_view::tr(ru,"Transfer entire box to P",u8"Передать коробку игроку P"):
                    stacked?journal_view::tr(ru,"Transfer one to player P",u8"Передать 1 шт. игроку P"):journal_view::tr(ru,"Transfer to player P",u8"Передать игроку P");
                const auto label=offered_[n].slot==1?std::string(host_label):
                    std::string(peer_label)+std::to_string(offered_[n].slot);
                const float x=menu_x;const float y=menu_y+38.f*(item_options+n);
                line(x*sx,y*sy,label);painted_.options.push_back({remote_inventory_grid::rect(x,y,menu_w,38.f),offered_[n]});
            }
        }
        painted_.stamp(*view_,page_,logical_);
        font->SetColor(0xffffffff);font->Out(cursor_x_*sx,cursor_y_*sy,"%s","+");
        font->SetColor(old);
    }
};
// Native original use-binding loot overlay. Rows represent the host's
// exact confirmed eligible stock types, not fabricated quantities, IDs,
// local CInventoryItem instances or a copied actor0 CUIActorMenu.
inline void draw_box_menu(const static_surface::ManagedActionPanel& panel,CGameFont* font){
    namespace na=native_guest_action;
    if(!panel.box_visible()||!font||Device.dwWidth<640||Device.dwHeight<480)return;
    const bool ru=observer_action_display::russian(),multi=font->IsMultibyte();
    const auto old=font->GetColor();font->SetColor(0xffe6d9ba);
    const float sx=float(Device.dwWidth)/UI_BASE_WIDTH,sy=float(Device.dwHeight)/UI_BASE_HEIGHT;
    auto line=[&](float x,float y,const std::string& value){const auto bytes=journal_view::font_bytes(value,multi,ru);font->Out(x*sx,y*sy,"%s",bytes.c_str());};
    line(360.f,120.f,journal_view::tr(ru,"Nearby loot: available items",u8"Доступный лут рядом"));
    CUIStatic icon("OXRMP native loot icon");icon.SetShader(InventoryUtilities::GetEquipmentIconsShader());icon.SetStretchTexture(true);icon.TextureOn();
    unsigned shown=0;
    for(unsigned n=0;n<11;++n){
        if(!panel.box_slot_available(n))continue;
        const float y=170.f+39.f*shown++;
        // The signed provider names the exact original offered section,
        // never a fabricated local item, inventory NETID, or quantity.
        const char* sect=nullptr;
        if(n==9){const auto* row=native_weapon::find(panel.view()->box_weapon_section);if(row)sect=row->name;}
        else if(n==10)sect=native_weapon::ammo_section(panel.view()->box_ammo_type);
        else{
            const auto kind=n==0?personal::Kind::medkit:n==1?personal::Kind::bandage:n==6?personal::Kind::echo:n==7?personal::Kind::jacket:n==8?personal::Kind::medusa:na::extended_kinds[n-2];
            sect=n==7?"stalker_outfit":section(kind);
        }
        const auto rect=icon_rect(sect);
        if(rect){const float scale=(std::min)(104.f/rect->width(),34.f/rect->height());
            icon.SetTextureRect(*rect);icon.SetWndPos(Fvector2().set(360.f,y));icon.SetWndSize(Fvector2().set(rect->width()*scale,rect->height()*scale));icon.DrawTexture();}
        if(n<9)font->Out(478.f*sx,(y+2.f)*sy,"%u.",n+1);
        else line(478.f,y+2.f,n==9?"0.":"-.");
        if(sect&&pSettings&&pSettings->section_exist(sect)&&pSettings->line_exist(sect,"inv_name")){
            const auto name=StringTable().translate(pSettings->r_string(sect,"inv_name"));
            if(name.c_str()){
                if(n==10)font->Out(510.f*sx,(y+2.f)*sy,"%s x%u",name.c_str(),unsigned(panel.view()->box_ammo_count));
                else font->Out(510.f*sx,(y+2.f)*sy,"%s",name.c_str());
            }
        }
    }
    if(!shown)line(360.f,175.f,journal_view::tr(ru,"Waiting for host / no supported item",u8"Ожидание хоста / нет доступного предмета"));
    if(panel.view()&&panel.last()&&(na::box_verb(*panel.last())||na::expanded_box_verb(*panel.last())||na::corpse_gear_verb(*panel.last())||na::typed_box_verb(*panel.last()))){
        const auto status=panel.view()->status;
        if(status==na::Status::applied)line(360.f,606.f,journal_view::tr(ru,"Item taken (host confirmed)",u8"Предмет взят (хост подтвердил)"));
        else if(status==na::Status::denied||status==na::Status::stale)line(360.f,606.f,journal_view::tr(ru,"Item not taken / source changed",u8"Предмет не взят / источник изменился"));
    }
    line(360.f,640.f,journal_view::tr(ru,"1-9 / 0 / -: take one item | ESC: close",u8"1-9 / 0 / -: взять предмет | ESC: закрыть"));
    font->SetColor(old);
}

}
