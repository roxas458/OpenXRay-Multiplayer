#pragma once
#include "oxrmp/entity_probe.hpp"
class xrServer;
class xrClientData;
class CSE_Abstract;
namespace oxrmp::stock_probe {
struct Sample {entity_probe::Source source;entity_probe::Stalker row;};
// On stock Process_update's owner thread, immediately after successful stock size validation.
void updated(xrServer&,const xrClientData* sender,const CSE_Abstract&) noexcept;
// On the game's main thread. A detached value; NEVER expose the CSE/registry to ENet.
std::optional<Sample> current() noexcept;
}
namespace oxrmp::native {
void submit_stock_probe(const std::optional<stock_probe::Sample>&) noexcept;
}
