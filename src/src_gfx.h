#pragma once

#ifdef FCF_GFX_XSDK
#include "gfx_xsdk.h"
#elif defined(FCF_GFX_VK)
#include "gfx_vk.h"
#else
#include "gfx_gl.h"

namespace gfx {
inline void rtFrame(V3, float) {}
inline int  rtPreset() { return 0; }
inline void rtSetPreset(int) {}
inline void rtInvalidateStatic() {}
} // namespace gfx
#endif
