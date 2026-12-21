// SPDX-License-Identifier: MIT
#include <SDL3/SDL.h>
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlrenderer3.h>

#include <array>
#include <cstdint>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "ui/render_backend.h"

namespace curia::ui {

namespace {

class SdlRendererBackend final : public IRenderBackend {
public:
    ~SdlRendererBackend() override { shutdown(); }

    bool init(SDL_Window* window) override {
        renderer_ = SDL_CreateRenderer(window, nullptr);
        if (renderer_ == nullptr) {
            std::fprintf(stderr, "SDL_CreateRenderer failed: %s\n", SDL_GetError());
            return false;
        }
        SDL_SetRenderVSync(renderer_, 1);
        if (!ImGui_ImplSDL3_InitForSDLRenderer(window, renderer_)) {
            std::fprintf(stderr, "ImGui_ImplSDL3_InitForSDLRenderer failed\n");
            shutdown();
            return false;
        }
        if (!ImGui_ImplSDLRenderer3_Init(renderer_)) {
            std::fprintf(stderr, "ImGui_ImplSDLRenderer3_Init failed\n");
            ImGui_ImplSDL3_Shutdown();
            shutdown();
            return false;
        }
        initialised_ = true;
        return true;
    }

    void processEvent(const SDL_Event& event) override { ImGui_ImplSDL3_ProcessEvent(&event); }

    void beginFrame() override {
        ImGui_ImplSDLRenderer3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();
    }

    void endFrame() override {
        ImGui::Render();
        const ImGuiIO& io = ImGui::GetIO();
        SDL_SetRenderScale(renderer_, io.DisplayFramebufferScale.x, io.DisplayFramebufferScale.y);
        SDL_SetRenderDrawColor(renderer_, clear_[0], clear_[1], clear_[2], clear_[3]);
        SDL_RenderClear(renderer_);
        ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer_);
        if (!capturePath_.empty()) {
            saveCapture();
        }
        SDL_RenderPresent(renderer_);
    }

    void captureNextFrame(std::string path) override {
        capturePath_ = std::move(path);
        captureSaved_ = false;
    }

    bool captureSaved() const override { return captureSaved_; }

    void setClearColor(std::uint8_t r, std::uint8_t g, std::uint8_t b, std::uint8_t a) override {
        clear_ = {r, g, b, a};
    }

    Picture loadPicture(const EmbeddedBytes& png) override {
        Picture picture;
        SDL_IOStream* stream = SDL_IOFromConstMem(png.data, png.size);
        SDL_Surface* surface = stream != nullptr ? SDL_LoadPNG_IO(stream, true) : nullptr;
        SDL_Texture* texture =
            surface != nullptr ? SDL_CreateTextureFromSurface(renderer_, surface) : nullptr;
        if (texture == nullptr) {
            std::fprintf(stderr, "loading a picture failed: %s\n", SDL_GetError());
        } else {
            textures_.push_back(texture);
            SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_LINEAR);
            // imgui_impl_sdlrenderer3 takes the SDL_Texture* as the texture id.
            picture.id = static_cast<ImTextureID>(reinterpret_cast<std::uintptr_t>(texture));
            picture.aspect = static_cast<float>(surface->w) / static_cast<float>(surface->h);
        }
        SDL_DestroySurface(surface);
        return picture;
    }

    void shutdown() override {
        for (SDL_Texture* texture : textures_) {
            SDL_DestroyTexture(texture);
        }
        textures_.clear();
        if (initialised_) {
            ImGui_ImplSDLRenderer3_Shutdown();
            ImGui_ImplSDL3_Shutdown();
            initialised_ = false;
        }
        if (renderer_ != nullptr) {
            SDL_DestroyRenderer(renderer_);
            renderer_ = nullptr;
        }
    }

    std::string rendererName() const override {
        const char* name = renderer_ != nullptr ? SDL_GetRendererName(renderer_) : nullptr;
        return name != nullptr ? name : "none";
    }

private:
    // Reads the frame back before it is presented (the back buffer is undefined after
    // SDL_RenderPresent) and writes it as a BMP file.
    void saveCapture() {
        const std::string path = std::move(capturePath_);
        capturePath_.clear();
        SDL_SetRenderScale(renderer_, 1.0F, 1.0F);  // read the whole frame, in pixels
        SDL_Surface* surface = SDL_RenderReadPixels(renderer_, nullptr);
        if (surface == nullptr) {
            std::fprintf(stderr, "SDL_RenderReadPixels failed: %s\n", SDL_GetError());
            return;
        }
        captureSaved_ = SDL_SaveBMP(surface, path.c_str());
        if (!captureSaved_) {
            std::fprintf(stderr, "SDL_SaveBMP failed: %s\n", SDL_GetError());
        }
        SDL_DestroySurface(surface);
    }

    SDL_Renderer* renderer_ = nullptr;
    std::vector<SDL_Texture*> textures_;
    std::string capturePath_;
    bool captureSaved_ = false;
    std::array<std::uint8_t, 4> clear_ = {24, 20, 16, 255};
    bool initialised_ = false;
};

}  // namespace

std::unique_ptr<IRenderBackend> createSdlRendererBackend() {
    return std::make_unique<SdlRendererBackend>();
}

}  // namespace curia::ui
