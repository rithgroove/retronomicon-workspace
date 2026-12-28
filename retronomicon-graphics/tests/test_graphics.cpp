#include <catch2/catch_test_macros.hpp>
#include <stdexcept>

#include "retronomicon/asset/font_asset.h"
#include "retronomicon/asset/image_asset.h"
#include "retronomicon/graphics/renderer/rendering_server.h"
#include "retronomicon/graphics/texture/texture_manager.h"
#include "retronomicon/math/vector_point_extensions.h"

namespace {
using namespace retronomicon;
using namespace retronomicon::graphics;
using namespace retronomicon::graphics::renderer;

class TestTexture : public Texture {
public:
    int getWidth() const override { return 8; }
    int getHeight() const override { return 8; }
    void bind() const override {}
    void unbind() const override {}
};

class TestFont : public asset::FontAsset {
public:
    TestFont() : FontAsset("test", 12) {}
    bool load() override { return true; }
    void unload() override {}
    bool isLoaded() const noexcept override { return true; }
};

class Factory : public ITextureFactory {
public:
    TexturePtr createTexture(std::shared_ptr<asset::ImageAsset>) override { return nullptr; }
    TexturePtr createTexture(std::shared_ptr<asset::FontAsset>) override {
        return std::make_shared<TestTexture>();
    }
};

class RecordingRenderer : public IRenderer {
public:
    void init() override {}
    void shutdown() override {}
    void clear() override { events.push_back("clear"); }
    void show() override { events.push_back("show"); }
    int getWidth() const override { return 800; }
    int getHeight() const override { return 450; }
    void render(TexturePtr, const Vec2&, const Vec2&, float, float) override {
        FAIL("Expected a textured quad");
    }
    void renderQuad(TexturePtr, const Rect&, const Rect&, float, float alpha,
                    const Color& tint) override {
        events.push_back("quad");
        REQUIRE(alpha == 0.5f);
        REQUIRE(tint.a() == 1.0f);
    }
    std::vector<std::string> events;
};

TEST_CASE("Graphics links core geometry and image loading without the engine", "[graphics][core]") {
    // Exercise out-of-line symbols from both libraries through Graphics alone.
    const math::Point point(4, 6);
    const Vec2 offset(3, -2);
    REQUIRE(point + offset == math::Point(7, 4));
    REQUIRE(point - offset == math::Point(1, 8));
    REQUIRE((offset + point).x == 7);
    REQUIRE((offset - point).y == -8);
    REQUIRE_THROWS_AS(asset::ImageAsset(""), std::runtime_error);
}

TEST_CASE("Draws sort by layer then depth and preserve ties", "[graphics]") {
    RenderQueue queue;
    const auto add = [&](int layer, int depth, float x) {
        DrawCommand cmd;
        cmd.layer = layer;
        cmd.zIndex = depth;
        cmd.destination = Rect(x, 0, 8, 8);
        queue.submit(cmd);
    };
    add(1, 0, 2);
    add(0, 9, 0);
    add(1, 0, 3);
    add(1, -1, 1);
    queue.sort();
    REQUIRE(queue.commands().size() == 4);
    for (int i = 0; i < 4; ++i) {
        REQUIRE(queue.commands()[i].destination.getX() == i);
    }
}

TEST_CASE("A frame owns queued textures and applies opacity once", "[graphics]") {
    RecordingRenderer renderer;
    RenderingServer server(renderer);
    server.beginFrame();
    server.submit({});
    std::weak_ptr<Texture> texture;
    {
        DrawCommand command;
        command.texture = std::make_shared<TestTexture>();
        texture = command.texture;
        command.tint = Color(1, 1, 1, 0.5f);
        server.submit(command);
    }
    REQUIRE_FALSE(texture.expired());
    server.endFrame();
    REQUIRE(texture.expired());
    server.beginFrame();
    server.endFrame();
    const std::vector<std::string> expected{"clear", "quad", "show", "clear", "show"};
    REQUIRE(renderer.events == expected);
}

TEST_CASE("Texture cache reuses a font atlas until cleared", "[graphics]") {
    Factory factory;
    TextureManager manager(factory);
    auto font = std::make_shared<TestFont>();
    auto first = manager.createTexture(font);
    REQUIRE(first);
    REQUIRE(manager.createTexture(font) == first);
    manager.clear();
    REQUIRE(manager.createTexture(font) != first);
}
} // namespace
