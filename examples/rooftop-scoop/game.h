#pragma once

#include "retronomicon/asset/font_asset.h"
#include "retronomicon/engine/game_engine.h"
#include "retronomicon/manager/texture_manager.h"

#include <memory>
#include <string>

// Joins the conversation and platformer modules into one game. Only main.cpp picks a driver.
namespace rooftop_scoop {

constexpr int fontSize = 20;

struct Files {
    std::string root;     ///< Folder that contains asset/ with the story's pictures.
    std::string stories;  ///< Folder with rooftop_scoop.json.
    std::string rooftops; ///< Folder of the platformer demo, with its asset/ and level/.
    std::string controls = {}; ///< File for the player's keys. If empty, they are not saved.
};

/**
 * Register every scene and show the logo.
 *
 * Scenes: "splash", "title", "controls", "story" and "rooftops". The story leads into the level, and the
 * level back to the title. Throws std::exception if a file is missing or invalid.
 */
void setup(const std::shared_ptr<retronomicon::engine::GameEngine>& engine,
           const std::shared_ptr<retronomicon::manager::TextureManager>& textures,
           const std::shared_ptr<retronomicon::asset::FontAsset>& font,
           const Files& files);

} // namespace rooftop_scoop
