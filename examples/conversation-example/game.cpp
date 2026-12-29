#include "game.h"

#include "retronomicon/conversation/character_loader.h"
#include "retronomicon/conversation/conversation_loader.h"
#include "retronomicon/conversation/dialogue_scene.h"
#include "retronomicon/scene/menu/menu_scene.h"
#include "retronomicon/scene/splash/splash_scene.h"

namespace conversation_example {

using namespace retronomicon;
using conversation::CharacterLoader;
using conversation::ConversationLoader;
using conversation::DialogueScene;

void setup(const std::shared_ptr<engine::GameEngine>& engine,
           const std::shared_ptr<manager::TextureManager>& textures,
           const std::shared_ptr<asset::FontAsset>& font,
           const Files& files, const std::string& initialScene) {
    // The engine owns the scenes, so their callbacks must not own the engine.
    const auto show = [weak = std::weak_ptr(engine)](const char* scene) {
        return [weak, scene] {
            if (const auto game = weak.lock()) game->changeScene(scene);
        };
    };
    const std::string images = files.root + "/asset/image/";
    engine->getRenderingServer()->setLogicalSize(width, height);
    engine->getInputMap()->bindMenuActions();

    engine->registerScene("splash", std::make_shared<scene::splash::SplashScene>(
        engine, textures, images + "retronomicon_logo_v2.png", "menu"));

    auto menu = std::make_shared<scene::menu::MenuScene>(engine, textures, images + "menu_background.png");
    menu->setNineSliceImage(images + "space.png");
    menu->setFont(font);
    menu->setFontColor(std::make_shared<graphics::Color>(graphics::Color::White()),
                       std::make_shared<graphics::Color>(1.0f, 0.85f, 0.4f, 1.0f));
    menu->addItem("The Scoop", show("scoop"));
    menu->addItem("Interview", show("interview"));
    menu->addItem("Exit", [weak = std::weak_ptr(engine)] {
        if (const auto game = weak.lock()) game->stop();
    });
    engine->registerScene("menu", menu);

    conversation::DialogueStyle style;
    style.font = font;
    style.panelImage = "asset/image/space.png";
    const auto characters = CharacterLoader::loadCatalog(
        files.root + "/asset/conversation/characters.json", files.root);
    const auto addStory = [&](const char* name, const std::string& path) {
        auto story = std::make_shared<DialogueScene>(
            engine, textures, ConversationLoader::loadFromFile(path), characters, style, files.root);
        story->setOnClosed(show("menu"));
        engine->registerScene(name, story);
    };
    addStory("scoop", files.stories + "/the_scoop.json");
    addStory("interview", files.root + "/asset/conversation/conversation.json");

    engine->changeScene(initialScene);
}

} // namespace conversation_example
