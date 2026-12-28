#pragma once
#include <chrono>

namespace oxrmp::checkpoint_transfer {
// Existing host admission window after offering a selected image, shared by
// the remote title and transport so local checks cannot cut it in half.
// Fixed deadline for slow, progressing checkpoint transfers. Admission beyond
// it still requires a separately verified active native role; UI progress cannot renew it.
inline constexpr auto hard_timeout=std::chrono::minutes(20);
inline constexpr auto selected_timeout=std::chrono::seconds(120);
}
