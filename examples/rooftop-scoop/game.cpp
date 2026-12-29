#include "game.h"

// The game file of the platformer demo, which provides the title screen and the level.
#include "../../retronomicon-platformer-demo/game.h"

#include "retronomicon/conversation/character_loader.h"
#include "retronomicon/conversation/conversation_loader.h"
#include "retronomicon/conversation/dialogue_scene.h"
#include "retronomicon/scene/splash/splash_scene.h"

namespace rooftop_scoop {
using namespace retronomicon;
using platformer_demo::show;

void setup(const std::shared_ptr<engine::GameEngine>& engine,
           const std::shared_ptr<manager::TextureManager>& textures,
           const std::shared_ptr<asset::FontAsset>& font,
           const Files& files) {
    platformer_demo::addRooftops(engine, textures, font, files.rooftops, "title");
    platformer_demo::addControls(engine, textures, font, files.rooftops, files.controls);
    platformer_demo::addTitle(engine, textures, font, files.rooftops,
                              {"Rooftop Scoop", "A story and a run", "Every headline needs a hero."},
                              {{"Play", show(engine, "story")},
                               {"Rooftops only", show(engine, "rooftops")},
                               {"Controls", show(engine, "controls")},
                               {"Exit", platformer_demo::stop(engine)}});

    conversation::DialogueStyle style;
    style.font = font;
    style.panelImage = "asset/image/space.png";
    auto story = std::make_shared<conversation::DialogueScene>(
        engine, textures, conversation::ConversationLoader::loadFromFile(files.stories + "/rooftop_scoop.json"),
        conversation::CharacterLoader::loadCatalog(files.root + "/asset/conversation/characters.json", files.root),
        style, files.root);
    story->setOnClosed(show(engine, "rooftops"));
    engine->registerScene("story", story);

    engine->registerScene("splash", std::make_shared<scene::splash::SplashScene>(
        engine, textures, files.root + "/asset/image/retronomicon_logo_v2.png", "title"));
    engine->changeScene("splash");
}

} // namespace rooftop_scoop
