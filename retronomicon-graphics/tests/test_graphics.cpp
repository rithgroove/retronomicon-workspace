#include <catch2/catch_test_macros.hpp>
#include <stdexcept>

#include "retronomicon/asset/font_asset.h"
#include "retronomicon/asset/image_asset.h"
#include "retronomicon/graphics/renderer/quad_parameters.h"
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

TEST_CASE("Quads resolve the anchor in destination pixels and multiply opacity once", "[graphics]") {
    const Rect target({156, 152}, {0.25f, 0.75f}, 64, 32);
    const Color tint(0.25f, 0.5f, 1, 0.5f);
    const QuadParameters quad(target, Rect(1, 1, 2, 2), 0.5f, tint);
    REQUIRE(quad.pivot.x == 16);
    REQUIRE(quad.pivot.y == 24);
    REQUIRE(quad.tint.r() == 0.25f);
    REQUIRE(quad.tint.a() == 0.25f);
    REQUIRE(QuadParameters(target, quad.source, 2, tint).tint.a() == 0.5f);
    REQUIRE(QuadParameters(target, quad.source, -1, tint).tint.a() == 0);
}

TEST_CASE("Atlas crops use whole texels and reject invalid source regions", "[graphics]") {
    const TestTexture texture;
    const auto resolve = [](Rect crop) {
        return QuadParameters(Rect(0, 0, 64, 32), crop, 1, Color::White());
    };
    const auto full = resolve(Rect(0, 0, 8, 8));
    REQUIRE(full.fits(texture));
    REQUIRE_FALSE(full.isCrop(texture));
    const auto crop = resolve(Rect(4.25f, 5.5f, 4.75f, 3));
    REQUIRE(crop.fits(texture));
    REQUIRE(crop.isCrop(texture));
    REQUIRE(crop.source.getX() == 4);
    REQUIRE(crop.source.getY() == 5);
    REQUIRE(crop.source.getWidth() == 4);
    REQUIRE_FALSE(resolve(Rect(-1, 0, 1, 1)).fits(texture));
    REQUIRE_FALSE(resolve(Rect(0, 0, 0, 2)).fits(texture));
    REQUIRE_FALSE(resolve(Rect(6, 0, 3, 1)).fits(texture));
    REQUIRE_FALSE(resolve(Rect(0, 7, 1, 2)).fits(texture));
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

TEST_CASE("Frame statistics count work after sorting", "[graphics][statistics]") {
    RecordingRenderer renderer;
    RenderingServer server(renderer);
    REQUIRE(server.statistics().submittedCommands == 0);
    const TexturePtr textures[] = {std::make_shared<TestTexture>(), std::make_shared<TestTexture>()};
    const auto drawFrame = [&](bool separateLayers) {
        server.beginFrame();
        server.submit({}); // Commands without a texture are dropped.
        for (int i = 0; i < 6; ++i) {
            DrawCommand command;
            command.texture = textures[i % 2];
            command.tint = Color(1, 1, 1, 0.5f);
            command.layer = separateLayers ? i % 2 : 0;
            server.submit(command);
        }
        server.endFrame();
    };

    drawFrame(false);
    REQUIRE(server.statistics().submittedCommands == 6);
    REQUIRE(server.statistics().rendererCalls == 6);
    REQUIRE(server.statistics().textureChanges == 6);
    drawFrame(true);
    REQUIRE(server.statistics().rendererCalls == 6);
    REQUIRE(server.statistics().textureChanges == 2);

    server.beginFrame();
    REQUIRE(server.statistics().submittedCommands == 6);
    server.endFrame();
    REQUIRE(server.statistics().submittedCommands == 0);
    REQUIRE(server.statistics().rendererCalls == 0);
    REQUIRE(server.statistics().textureChanges == 0);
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
