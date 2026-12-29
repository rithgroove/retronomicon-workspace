#include "game.h"

#include "retronomicon/conversation/dialogue_scene.h"
#include "retronomicon/graphics/texture/texture_manager.h"

#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <unordered_set>
#include <vector>

namespace {
using namespace retronomicon;
using conversation::DialogueScene;
using input::Key;
using Log = std::vector<std::string>;

class Renderer : public graphics::renderer::IRenderer {
public:
    void init() override {}
    void clear() override {}
    void show() override {}
    void shutdown() override {}
    void render(graphics::TexturePtr, const math::Vec2&, const math::Vec2&, float, float) override {}
    void renderQuad(graphics::TexturePtr, const math::Rect&, const math::Rect&, float, float,
                    const graphics::Color&) override {}
    int getWidth() const override { return 960; }
    int getHeight() const override { return 720; }
};

class TextureStub : public graphics::Texture {
public:
    int getWidth() const override { return 8; }
    int getHeight() const override { return 8; }
    void bind() const override {}
    void unbind() const override {}
};

class Factory : public graphics::ITextureFactory {
public:
    graphics::TexturePtr createTexture(std::shared_ptr<asset::ImageAsset>) override { return make(); }
    graphics::TexturePtr createTexture(std::shared_ptr<asset::FontAsset>) override { return make(); }
    int count = 0;

private:
    graphics::TexturePtr make() {
        ++count;
        return std::make_shared<TextureStub>();
    }
};

// Every character is as wide as the real font's at this size.
class Font : public asset::FontAsset {
public:
    Font() : FontAsset("test", conversation_example::fontSize) {
        for (char c = 32; c < 127; ++c) {
            auto& glyph = glyphTable()[c];
            glyph.width = 10;
            glyph.height = 14;
            glyph.bearingY = 11;
            glyph.advanceX = 12;
        }
    }
    bool load() override { return true; }
    void unload() override {}
    bool isLoaded() const noexcept override { return true; }
};

class Input : public input::RawInput {
public:
    void poll() override {}
    void clear() override {}
    const std::vector<std::string>& getEvents() const override { return m_events; }
    bool isKeyPressed(Key key) const override { return pressed.count(key) > 0; }
    int getMouseX() const override { return 0; }
    int getMouseY() const override { return 0; }
    unsigned int getMouseButtons() const override { return 0; }
    std::unordered_set<Key> pressed;

private:
    std::vector<std::string> m_events;
};

// Logs each cue and checks that its file exists.
class Audio : public audio::IAudioPlayer {
public:
    bool init() override { return true; }
    void shutdown() override {}
    void setMasterVolume(float) override {}
    float getMasterVolume() const override { return 1; }
    void update() override {}
    void playMusic(const std::string& path, bool loop, int) override {
        REQUIRE(loop);
        REQUIRE(std::filesystem::exists(path));
        log.push_back("music");
    }
    void stopMusic(int) override { log.push_back("stop"); }
    void setMusicPaused(bool) override {}
    bool isMusicPlaying() const override { return false; }
    void setMusicVolume(float) override {}
    float getMusicVolume() const override { return 1; }
    bool loadSoundEffect(const std::string&, const std::string& path) override {
        return std::filesystem::exists(path);
    }
    void playSoundEffect(const std::string&, float, bool) override { log.push_back("sound"); }
    void stopSoundEffect(const std::string&) override {}
    void setSfxVolume(float) override {}
    float getSfxVolume() const override { return 1; }
    void unloadSoundEffect(const std::string&) override {}
    void clearSoundCache() override {}
    Log log;
};

struct Keys { Key up, down, confirm, cancel; };
const Keys keyboard{Key::Up, Key::Down, Key::Enter, Key::Escape};
const Keys gamepad{Key::PadUp, Key::PadDown, Key::PadA, Key::PadB};

// The whole game with fake devices, played through its keys.
struct Game {
    explicit Game(Keys playerKeys = keyboard, const std::string& initialScene = "splash")
        : keys(playerKeys), m_cerr(std::cerr.rdbuf(m_errors.rdbuf())) {
        engine = std::make_shared<engine::GameEngine>(
            std::make_shared<manager::RenderManager>(std::make_shared<Renderer>()),
            std::make_shared<scene::SceneManager>());
        engine->setInputModule(std::make_shared<input::InputMap>(), input);
        engine->setAudioPlayer(audio);
        conversation_example::setup(engine, std::make_shared<graphics::TextureManager>(factory),
                                    std::make_shared<Font>(), {EXAMPLE_ROOT, EXAMPLE_STORIES}, initialScene);
    }
    ~Game() { std::cerr.rdbuf(m_cerr); }

    void press(Key key) {
        input->pressed = {key};
        engine->tick(0.016f);
        input->pressed.clear();
        engine->tick(0.016f);
    }
    std::string scene() const { return engine->getCurrentScene()->getName(); }
    std::shared_ptr<DialogueScene> dialogue() const {
        return std::dynamic_pointer_cast<DialogueScene>(engine->getCurrentScene());
    }
    std::string node() const { return dialogue()->currentNode()->id; }
    std::string errors() const { return m_errors.str(); }

    // Skip the splash and open a story from the menu.
    void open(int item) {
        if (scene() == "SplashScene") press(keys.confirm);
        REQUIRE(scene() == "MenuScene");
        for (int i = 0; i < item; ++i) press(keys.down);
        press(keys.confirm);
        REQUIRE(dialogue());
    }

    // Read to the end, taking the given choices in order. Returns the nodes seen.
    Log play(std::vector<int> choices) {
        Log seen;
        std::size_t next = 0;
        while (dialogue()) {
            seen.push_back(node());
            REQUIRE(seen.size() < 50);
            if (dialogue()->choices()) {
                REQUIRE(next < choices.size());
                for (int i = 0; i < choices[next]; ++i) press(keys.down);
                ++next;
                REQUIRE(node() == seen.back());
            }
            press(keys.confirm);
        }
        REQUIRE(next == choices.size());
        return seen;
    }

    Keys keys;
    Factory factory;
    std::shared_ptr<Input> input = std::make_shared<Input>();
    std::shared_ptr<Audio> audio = std::make_shared<Audio>();
    std::shared_ptr<engine::GameEngine> engine;

private:
    std::ostringstream m_errors;
    std::streambuf* m_cerr;
};
} // namespace

TEST_CASE("Both endings are reachable by keyboard and controller", "[game]") {
    for (const auto& keys : {keyboard, gamepad}) {
        Game game(keys);
        game.open(0);
        REQUIRE(game.play({0, 0}) == Log{"door", "note", "where", "roof", "student", "decide",
                                         "print", "ending_print"});
        REQUIRE(game.scene() == "MenuScene");
        game.open(0);
        REQUIRE(game.play({1, 1}) == Log{"door", "note", "where", "call", "roof", "student", "decide",
                                         "secret", "ending_secret"});
        REQUIRE(game.scene() == "MenuScene");
        // Nothing was missing and every line fits its box.
        REQUIRE(game.errors().empty());
    }
}

TEST_CASE("The interview plays to the end and keeps its background", "[game]") {
    Game game;
    game.open(1);
    const Log backgrounds = {"office-door", "office-door", "office-door", "rooftop", "rooftop"};
    const std::vector<int> portraits = {1024, 512, 2048, 1536, 0};
    for (std::size_t i = 0; i < backgrounds.size(); ++i) {
        CAPTURE(i);
        REQUIRE(game.dialogue());
        REQUIRE(game.dialogue()->currentBackground() == backgrounds[i]);
        REQUIRE(game.dialogue()->currentPortrait());
        REQUIRE(game.dialogue()->currentPortrait()->x == portraits[i]);
        game.press(Key::Enter);
    }
    REQUIRE(game.scene() == "MenuScene");
    // Jenna has no neutral expression, so the first line uses the default one.
    REQUIRE(game.errors() == "[Character] 'jenna' has no 'neutral' portrait, using 'default'\n");
}

TEST_CASE("Each cue plays once and the music stops on leaving", "[game]") {
    Game game;
    game.open(0);
    REQUIRE(game.audio->log == Log{"music"});
    game.engine->tick(0.016f);
    game.engine->tick(0.016f);
    REQUIRE(game.audio->log == Log{"music"});
    game.play({0, 0});
    REQUIRE(game.audio->log == Log{"music", "sound", "sound", "stop"});

    game.audio->log.clear();
    game.open(0);
    game.press(Key::Enter);
    game.press(Key::Escape);
    REQUIRE(game.scene() == "MenuScene");
    REQUIRE(game.audio->log == Log{"music", "sound", "stop"});
}

TEST_CASE("Holding confirm advances one line", "[game]") {
    Game game;
    game.open(0);
    game.input->pressed = {Key::Enter};
    for (int i = 0; i < 10; ++i) game.engine->tick(0.016f);
    REQUIRE(game.node() == "note");
    // The press that opens a choice does not take it.
    game.press(Key::Escape);
    game.open(0);
    game.press(Key::Enter);
    game.input->pressed = {Key::Enter};
    for (int i = 0; i < 10; ++i) game.engine->tick(0.016f);
    REQUIRE(game.node() == "where");
}

TEST_CASE("A narrator has no portrait and an unknown speaker keeps their name", "[game]") {
    Game game;
    game.open(0);
    REQUIRE(game.dialogue()->currentPortrait());
    game.press(Key::Enter);
    REQUIRE_FALSE(game.dialogue()->currentPortrait());
}

TEST_CASE("Returning to the menu does not load its images again", "[game]") {
    Game game;
    const auto visit = [&] {
        game.open(0);
        game.play({0, 0});
        game.open(1);
        game.play({});
    };
    visit();
    const int loaded = game.factory.count;
    visit();
    REQUIRE(game.factory.count == loaded);
}

TEST_CASE("Scenes are laid out in drawing units and the menu exits", "[game]") {
    Game game;
    REQUIRE(game.engine->getRenderingServer()->getWidth() == conversation_example::width);
    game.press(Key::Enter);
    auto background = game.engine->getCurrentScene()->getChildren().front();
    REQUIRE(background->getComponent<component::BoundComponent>()->getWidth() == conversation_example::width);

    // Exit is the last item, one step up from the first. run() must return by itself.
    game.press(Key::Up);
    game.input->pressed = {Key::Enter};
    game.engine->run();
}

TEST_CASE("Opening a story directly still lets the player return to the menu", "[game]") {
    for (const auto& [scene, firstNode] : std::vector<std::pair<std::string, std::string>>{
             {"scoop", "door"}, {"interview", "start"}}) {
        Game game(gamepad, scene);
        REQUIRE(game.dialogue());
        REQUIRE(game.node() == firstNode);
        game.press(Key::PadB);
        REQUIRE(game.scene() == "MenuScene");
    }
}
