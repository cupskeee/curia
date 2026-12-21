// SPDX-License-Identifier: MIT
#include "ui/art.h"

#include <cstdio>

#include "ui/render_backend.h"

namespace curia::ui {

ViewArt loadArt(IRenderBackend& backend) {
    ViewArt art;
    art.advisor = backend.loadPicture(bundledAdvisorImage());
    art.crest = backend.loadPicture(bundledCrestImage());
    if (!art.advisor.loaded() || !art.crest.loaded()) {
        std::fputs("curia: a bundled picture could not be loaded; the window goes without it\n",
                   stderr);
    }
    return art;
}

}  // namespace curia::ui
