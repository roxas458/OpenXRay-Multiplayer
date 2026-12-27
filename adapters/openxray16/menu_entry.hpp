#pragma once
class CUIMMShniaga;
namespace oxrmp::coop_menu {
enum class Entry { create, join, continue_campaign, settings };
const char* entry_text();
const char* submenu_text(unsigned);
void open(CUIMMShniaga&,Entry);
}
