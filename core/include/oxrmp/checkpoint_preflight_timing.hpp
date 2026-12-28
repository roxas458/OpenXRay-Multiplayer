#pragma once
#include <chrono>

namespace oxrmp::checkpoint_transfer {
// Existing host admission window after offering a selected image, shared by
// the remote title and transport so local checks cannot cut it in half.
inline constexpr auto selected_timeout=std::chrono::seconds(120);
}
