#pragma once
#include "peer_nickname.hpp"
#include "xrEngine/line_edit_control.h"
#include "xrUICore/EditBox/UIEditBox.h"
#include <SDL.h>
namespace oxrmp::coop_menu {
// SDL supplies UTF-8. Feed the original cursor/undo/selection code one
// deterministic byte per glyph, independent of the OS's current ANSI page.
class NameEdit final: public CUIEditBox {
    bool bound_=false;
    std::string staged_;
    void insert_staged() {
        for(char byte:staged_)ec().insert_character(byte);
    }
public:
    bool OnTextInput(pcstr text) override {
        if(!m_bInputFocus||!text)return false;
        const auto bytes=peer_nick::edit_bytes(text);
        // The shipping engine exports all three methods below. A private
        // callback lets its normal key dispatch bracket the inserted bytes
        // with clamp/selection, undo, native insertion, and cursor update.
        // No new xrEngine.dll symbol or changes to its class layout.
        if(!bound_){
            ec().assign_callback(SDL_SCANCODE_F24,text_editor::ks_free,Callback(this,&NameEdit::insert_staged));
            bound_=true;
        }
        staged_=bytes.size()>63?"?":bytes;
        ec().on_key_press(SDL_SCANCODE_F24);staged_.clear();return true;
    }
    bool OnKeyboardAction(int key,EUIMessages event) override {
        const auto mods=SDL_GetModState();
        const bool paste=(key==SDL_SCANCODE_V&&(mods&KMOD_CTRL))||(key==SDL_SCANCODE_INSERT&&(mods&KMOD_SHIFT));
        if(m_bInputFocus&&paste){
            if(event==WINDOW_KEY_PRESSED&&SDL_HasClipboardText())if(char* text=SDL_GetClipboardText()){
                OnTextInput(text);SDL_free(text);
            }
            return true;
        }
        if(m_bInputFocus&&key==SDL_SCANCODE_C&&(mods&KMOD_CTRL)){
            if(event==WINDOW_KEY_PRESSED&&ec().str_mark()&&*ec().str_mark())
                SDL_SetClipboardText(peer_nick::from_edit(ec().str_mark()).c_str());
            return true;
        }
        return CUIEditBox::OnKeyboardAction(key,event);
    }
};
}
