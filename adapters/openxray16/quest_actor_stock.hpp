#pragma once
#include "quest_actor_condition.hpp"
#include "PhraseScript.h"
#include <typeinfo>
namespace oxrmp::quest_actor_condition {
// Both helpers must be the actual pinned stock types. Subclasses may override
// virtual CheckInfo/TransferInfo and cannot be inferred from the stock fields.
inline std::optional<unsigned> dependencies(const CDialogScriptHelper* dialog,const CDialogScriptHelper* phrase)noexcept{
    if(!dialog||!phrase||typeid(*dialog)!=typeid(CDialogScriptHelper)||typeid(*phrase)!=typeid(CDialogScriptHelper))return {};
    return unsigned(dialog->OXRMP_ContextFlags()|phrase->OXRMP_ContextFlags());
}
}

#include "PhraseDialog.h"
namespace oxrmp::quest_actor_condition {
// Resolve an actual stock graph node locally. This is a pre-dialog diagnostic,
// not proof that this reply is available, nor that subsequent nodes are safe.
inline std::optional<unsigned> graph_dependencies(const CPhraseDialog* dialog,const shared_str& id)noexcept{
    if(!dialog||typeid(*dialog)!=typeid(CPhraseDialog)||!id.c_str()||!id.size()||id.size()>128)return {};
    const auto* data=dialog->get_sd();
    if(!data||!data->IsLoaded())return {};
    const auto* vertex=data->m_PhraseGraph.vertex(id);
    auto* node=vertex?vertex->data():nullptr;
    if(!node||typeid(*node)!=typeid(CPhrase)||node->GetID()!=id)return {};
    auto flags=dependencies(&data->m_ScriptDialogHelper,node->GetScriptHelper());
    if(flags&&node->OXRMP_HasDynamicText())*flags|=64u;
    return flags;
}
}
