#pragma once

#include "retronomicon/asset/font_asset.h"
#include "retronomicon/engine/game_engine.h"
#include "retronomicon/manager/texture_manager.h"

#include <memory>
#include <string>

// Everything here is shared by SDL, OpenGL and the headless tests. Only main.cpp picks a driver.
namespace conversation_example {

// Scenes lay themselves out in this size. The engine scales it to the window.
constexpr int width = 640;
constexpr int height = 480;
constexpr int fontSize = 20;

struct Files {
    std::string root;    ///< Folder that contains asset/.
    std::string stories; ///< Folder with this game's own stories.
};

/**
 * Bind the keys, register every scene and open the requested scene.
 *
 * Scenes: "splash", "menu", "interview" and "scoop". Throws std::exception if a story or
 * character file is missing or invalid.
 */
void setup(const std::shared_ptr<retronomicon::engine::GameEngine>& engine,
           const std::shared_ptr<retronomicon::manager::TextureManager>& textures,
           const std::shared_ptr<retronomicon::asset::FontAsset>& font,
           const Files& files, const std::string& initialScene = "splash");

} // namespace conversation_example
