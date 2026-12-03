// Launcher fonts with the Simplified Chinese glyphs the launcher's own text needs.
#pragma once

#include "trg/launcher.h"

namespace dcp {

// Replaces trg::LoadSystemFonts: Segoe UI covers Latin only, so the launcher's Chinese text would draw as boxes.
trg::Fonts LoadLauncherFonts(float size);

} // namespace dcp
