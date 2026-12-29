#include "game.h"
#include "../../retronomicon-platformer-demo/controls_scene.h"
#include "../../retronomicon-platformer-demo/game.h"
#include "level_search.h"
#include "test_fakes.h"

#include "retronomicon/conversation/dialogue_scene.h"
#include "retronomicon/platformer/level_loader.h"
#include "retronomicon/platformer/platformer_scene.h"

#include <catch2/catch_test_macros.hpp>

#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace retronomicon;
using input::Key;

namespace {

struct Game {
    std::shared_ptr<fakes::Input> keys = std::make_shared<fakes::Input>();
    fakes::Factory factory;
    std::shared_ptr<engine::GameEngine> engine = std::make_shared<engine::GameEngine>(
        std::make_shared<manager::RenderManager>(std::make_shared<fakes::Renderer>()),
        std::make_shared<scene::SceneManager>());
    std::ostringstream errors;
    std::streambuf* cerr = std::cerr.rdbuf(errors.rdbuf());

    Game() {
        engine->setInputModule(std::make_shared<input::InputMap>(), keys);
        engine->setAudioPlayer(std::make_shared<fakes::Audio>());
        rooftop_scoop::setup(engine, std::make_shared<graphics::TextureManager>(factory),
                             std::make_shared<fakes::Font>(), {EXAMPLE_ROOT, EXAMPLE_STORIES, EXAMPLE_ROOFTOPS});
        // The logo passes by itself.
        for (int i = 0; i < 1200 && scene() != "TitleScene"; ++i) engine->tick(0.016f);
        REQUIRE(scene() == "TitleScene");
    }
    ~Game() { std::cerr.rdbuf(cerr); }

    void press(Key key) {
        keys->pressed = {key};
        engine->tick(platformer::stepSeconds);
        keys->pressed.clear();
        engine->tick(platformer::stepSeconds);
    }
    std::string scene() const { return engine->getCurrentScene()->getName(); }
    std::string node() const {
        const auto story = std::dynamic_pointer_cast<conversation::DialogueScene>(engine->getCurrentScene());
        return story && story->currentNode() ? story->currentNode()->id : "";
    }
};

} // namespace

TEST_CASE("Both endings of the story lead to the roofs and then to the title", "[game]") {
    const auto level = platformer::LevelLoader::loadFromFile(std::string(EXAMPLE_ROOFTOPS) + "/level/rooftop_run.json");
    static const LevelSearch search(level, platformer_demo::movement());
    REQUIRE(search.finish >= 0);

    for (const bool keepSecret : {false, true}) {
        CAPTURE(keepSecret);
        Game game;
        game.press(Key::PadA);
        std::vector<std::string> seen;
        while (!game.node().empty() && seen.size() < 30) {
            seen.push_back(game.node());
            if (seen.back() == "decide" && keepSecret) game.press(Key::PadDown);
            // One frame, so that the level starts with the first replayed step.
            game.keys->pressed = {Key::PadA};
            game.engine->tick(platformer::stepSeconds);
            if (game.scene() == "PlatformerScene") break;
            game.keys->pressed.clear();
            game.engine->tick(platformer::stepSeconds);
        }
        REQUIRE(seen.back() == (keepSecret ? "miho_secret" : "miho_print"));
        REQUIRE(game.scene() == "PlatformerScene");

        const auto world = std::dynamic_pointer_cast<platformer::PlatformerScene>(game.engine->getCurrentScene());
        for (const auto& input : search.pathTo(search.finish)) {
            game.keys->pressed.clear();
            if (input.move > 0) game.keys->pressed.insert(Key::PadRight);
            if (input.move < 0) game.keys->pressed.insert(Key::PadLeft);
            if (input.jumpHeld) game.keys->pressed.insert(Key::PadA);
            game.engine->tick(platformer::stepSeconds);
        }
        REQUIRE(world->getWorld()->isCompleted());
        game.keys->pressed.clear();
        for (int i = 0; i < 40; ++i) game.engine->tick(platformer::stepSeconds);
        game.press(Key::PadA);
        REQUIRE(game.scene() == "TitleScene");
        // Nothing was missing and every line fits its box.
        REQUIRE(game.errors.str().empty());
    }
}

TEST_CASE("Story can be skipped and the level can be chosen by itself", "[game]") {
    Game game;
    game.press(Key::Enter);
    REQUIRE(game.node() == "door");
    game.press(Key::PadB);
    REQUIRE(game.scene() == "PlatformerScene");
    game.press(Key::PadStart);
    game.press(Key::PadUp);
    game.press(Key::PadA);
    REQUIRE(game.scene() == "TitleScene");

    game.press(Key::PadDown);
    game.press(Key::PadA);
    REQUIRE(game.scene() == "PlatformerScene");
    game.press(Key::PadStart);
    game.press(Key::PadUp);
    game.press(Key::PadA);

    // The controls are above "Exit" and lead back.
    game.press(Key::PadUp);
    game.press(Key::PadUp);
    game.press(Key::PadA);
    REQUIRE(std::dynamic_pointer_cast<platformer_demo::ControlsScene>(game.engine->getCurrentScene()));
    game.press(Key::PadB);
    REQUIRE(game.scene() == "TitleScene");

    game.press(Key::PadUp);
    game.keys->pressed = {Key::PadA};
    game.engine->run();
}
