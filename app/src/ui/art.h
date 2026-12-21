// SPDX-License-Identifier: MIT
#pragma once

#include <imgui.h>

#include "ui/fonts.h"

// The two pictures of the chat window (app/resources/art/README.md): the advisor's portrait and the
// crown over the title. Like the fonts they are part of the executable (cmake/EmbedFile.cmake).
namespace curia::ui {

class IRenderBackend;

EmbeddedBytes bundledAdvisorImage();
EmbeddedBytes bundledCrestImage();

struct Picture {
    // 0 = not loaded: the view draws nothing in its place.
    ImTextureID id = 0;
    float aspect = 1.0F;  // width over height

    [[nodiscard]] bool loaded() const { return id != 0; }
};

struct ViewArt {
    Picture advisor;
    Picture crest;
};

// After the backend's init(); the textures belong to the backend and go with its shutdown().
ViewArt loadArt(IRenderBackend& backend);

}  // namespace curia::ui
