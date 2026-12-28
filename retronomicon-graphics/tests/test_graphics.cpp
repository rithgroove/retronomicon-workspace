#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <iterator>
#include <optional>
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
    int getWidth() const override { return outputWidth; }
    int getHeight() const override { return outputHeight; }
    void setViewport(const Viewport& area, const Vec2& size) override {
        events.push_back("viewport");
        viewport = area;
        units = size;
    }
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
    int outputWidth = 800, outputHeight = 450;
    Viewport viewport;
    Vec2 units;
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
    REQUIRE(server.statistics().batches == 6);
    REQUIRE(server.statistics().textureChanges == 6);
    drawFrame(true);
    REQUIRE(server.statistics().batches == 2);
    REQUIRE(server.statistics().textureChanges == 2);

    server.beginFrame();
    REQUIRE(server.statistics().submittedCommands == 6);
    server.endFrame();
    REQUIRE(server.statistics().submittedCommands == 0);
    REQUIRE(server.statistics().batches == 0);
    REQUIRE(server.statistics().textureChanges == 0);
}

TEST_CASE("Letterboxing centers the logical aspect ratio", "[graphics][viewport]") {
    const auto check = [](Viewport actual, int x, int y, int width, int height) {
        REQUIRE(actual.x == x);
        REQUIRE(actual.y == y);
        REQUIRE(actual.width == width);
        REQUIRE(actual.height == height);
    };
    check(letterbox(800, 450, 800, 450), 0, 0, 800, 450);
    check(letterbox(1600, 900, 800, 450), 0, 0, 1600, 900);
    check(letterbox(1000, 450, 800, 450), 100, 0, 800, 450);  // wider output
    check(letterbox(1024, 768, 800, 450), 0, 96, 1024, 576);  // taller output
    check(letterbox(480, 320, 800, 450), 0, 25, 480, 270);    // smaller output
    check(letterbox(100, 100, 3, 2), 0, 16, 100, 67);         // odd bar pixel at the end
    check(letterbox(1, 1000, 1000, 1), 0, 499, 1, 1);
    check(letterbox(0, 450, 800, 450), 0, 0, 0, 0);
    check(letterbox(800, 450, 0, 450), 0, 0, 0, 0);
}

TEST_CASE("A logical size maps drawing units into the output", "[graphics][viewport]") {
    RecordingRenderer renderer;
    RenderingServer server(renderer);
    server.beginFrame();
    REQUIRE(renderer.events == std::vector<std::string>{"clear"});
    REQUIRE(server.getWidth() == 800);
    REQUIRE(server.outputToDrawing({30, 40}).x == 30);

    server.setLogicalSize(320, 240);
    renderer.outputWidth = 1000;
    renderer.outputHeight = 480;
    renderer.events.clear();
    server.beginFrame();
    REQUIRE(renderer.events == std::vector<std::string>{"clear", "viewport"});
    REQUIRE(renderer.viewport.x == 180);
    REQUIRE(renderer.viewport.width == 640);
    REQUIRE(renderer.units.x == 320);
    REQUIRE(renderer.units.y == 240);
    REQUIRE(server.getWidth() == 320);
    REQUIRE(server.getHeight() == 240);
    REQUIRE(server.outputToDrawing({180, 0}).x == 0);
    REQUIRE(server.outputToDrawing({500, 240}).x == 160);
    REQUIRE(server.outputToDrawing({500, 240}).y == 120);
    REQUIRE(server.outputToDrawing({0, 0}).x < 0);

    // The next frame follows a resized output.
    renderer.outputWidth = 320;
    server.beginFrame();
    REQUIRE(renderer.viewport.x == 0);
    REQUIRE(renderer.viewport.y == 120);

    server.setLogicalSize(0, 240);
    renderer.events.clear();
    server.beginFrame();
    REQUIRE(renderer.events == std::vector<std::string>{"clear"});
    REQUIRE(server.getHeight() == 480);
}

// Keeps what reaches the driver, with the clip active for each quad.
class ClipRecorder : public RecordingRenderer {
public:
    struct Draw {
        Rect destination;
        std::optional<Viewport> clip;
        float rotation;
    };
    std::vector<Draw> draws;
    std::optional<Viewport> clip;
    void clear() override { draws.clear(); }
    void setClip(const std::optional<Viewport>& area) override { clip = area; }
    void renderQuad(TexturePtr, const Rect& target, const Rect&, float rotation, float, const Color&) override {
        draws.push_back({target, clip, rotation});
    }
};

DrawCommand quadAt(const TexturePtr& texture, const Rect& destination) {
    DrawCommand command;
    command.texture = texture;
    command.source = Rect(0, 0, 8, 8);
    command.destination = destination;
    return command;
}

void checkArea(const std::optional<Viewport>& area, int x, int y, int width, int height) {
    REQUIRE(area);
    REQUIRE(area->x == x);
    REQUIRE(area->y == y);
    REQUIRE(area->width == width);
    REQUIRE(area->height == height);
}

TEST_CASE("Clips intersect, scale to output pixels, and end with their scope", "[graphics][clip]") {
    ClipRecorder renderer;
    RenderingServer server(renderer);
    server.setLogicalSize(400, 200); // 800 x 400 at (0, 25), so two pixels per unit
    const TexturePtr texture = std::make_shared<TestTexture>();
    const auto draw = quadAt(texture, Rect(0, 0, 8, 8));
    server.beginFrame();
    server.submit(draw);
    server.pushClip(Rect({50, 50}, {0.5f, 0.5f}, 40, 20)); // (30,40) to (70,60)
    server.submit(draw);
    server.pushClip(Rect(60, 0, 500, 500));
    server.submit(draw);
    auto own = draw;
    own.clip = Rect(0, 0, 65, 50);
    server.submit(own);
    server.pushClip(Rect(0, 0, 10, 10)); // no overlap
    server.submit(draw);
    server.popClip();
    server.popClip();
    server.popClip();
    server.submit(draw);
    server.endFrame();

    REQUIRE(renderer.draws.size() == 5);
    REQUIRE_FALSE(renderer.draws[0].clip);
    checkArea(renderer.draws[1].clip, 60, 105, 80, 40);
    checkArea(renderer.draws[2].clip, 120, 105, 20, 40);
    checkArea(renderer.draws[3].clip, 120, 105, 10, 20);
    REQUIRE_FALSE(renderer.draws[4].clip);
    REQUIRE_FALSE(renderer.clip);
    REQUIRE(server.statistics().submittedCommands == 5);
}

TEST_CASE("Unbalanced clips are reported", "[graphics][clip]") {
    ClipRecorder renderer;
    RenderingServer server(renderer);
    server.beginFrame();
    REQUIRE_THROWS_AS(server.popClip(), std::logic_error);
    server.pushClip(Rect(0, 0, 8, 8));
    REQUIRE_THROWS_AS(server.beginView({}), std::logic_error);
    REQUIRE_THROWS_AS(server.endFrame(), std::logic_error);
    server.beginFrame(); // A new frame recovers.
    server.endFrame();
}

TEST_CASE("Cameras pan and zoom around their origin", "[graphics][camera]") {
    const Vec2 size(200, 100);
    const Camera identity;
    const Rect rect({12, 34}, {0.25f, 0.75f}, 5, 6);
    const auto same = identity.toView(rect, size);
    REQUIRE(same.getX() == 12);
    REQUIRE(same.getY() == 34);
    REQUIRE(same.getWidth() == 5);
    REQUIRE(same.getHeight() == 6);

    const Camera camera{{10, 20}, 2, {0.5f, 0.5f}};
    REQUIRE(camera.toView(Vec2(10, 20), size).x == 100);
    REQUIRE(camera.toView(Vec2(10, 20), size).y == 50);
    const auto moved = camera.toView(rect, size);
    REQUIRE(moved.getX() == 104);
    REQUIRE(moved.getY() == 78);
    REQUIRE(moved.getWidth() == 10);
    REQUIRE(moved.getHeight() == 12);
    REQUIRE(moved.getAnchor().getX() == 0.25f);
    const auto world = camera.toWorld(camera.toView(Vec2(-3, 7), size), size);
    REQUIRE(world.x == Catch::Approx(-3));
    REQUIRE(world.y == Catch::Approx(7));
}

TEST_CASE("Views place cameras and draw in order", "[graphics][camera]") {
    ClipRecorder renderer;
    RenderingServer server(renderer);
    const TexturePtr texture = std::make_shared<TestTexture>();
    auto draw = quadAt(texture, Rect({10, 20}, {0.5f, 0.5f}, 8, 4));
    draw.rotation = 30;
    server.beginFrame();
    draw.layer = 5;
    server.submit(draw);
    server.beginView({{10, 20}, 2, {0.5f, 0.5f}}, Rect(400, 0, 400, 450));
    draw.layer = -5; // Still above the first view.
    server.submit(draw);
    server.pushClip(Rect(-1000, 20, 5000, 10)); // zoomed, then limited to the view
    server.submit(draw);
    server.popClip();
    REQUIRE_THROWS_AS(server.beginView({{}, 0}), std::invalid_argument);
    server.endFrame();

    REQUIRE(renderer.draws.size() == 3);
    REQUIRE(renderer.draws[0].destination.getX() == 10);
    REQUIRE_FALSE(renderer.draws[0].clip);
    REQUIRE(renderer.draws[1].destination.getX() == 600);
    REQUIRE(renderer.draws[1].destination.getY() == 225);
    REQUIRE(renderer.draws[1].destination.getWidth() == 16);
    REQUIRE(renderer.draws[1].rotation == 30);
    checkArea(renderer.draws[1].clip, 400, 0, 400, 450);
    checkArea(renderer.draws[2].clip, 400, 225, 400, 20);
}

TEST_CASE("Batches break at state changes and keep the sorted order", "[graphics][batch]") {
    const TexturePtr a = std::make_shared<TestTexture>(), b = std::make_shared<TestTexture>();
    RenderQueue queue;
    const auto add = [&](const TexturePtr& texture, bool crop, std::optional<Rect> clip, int layer) {
        auto command = quadAt(texture, Rect(float(queue.commands().size()), 0, 8, 8));
        if (crop) command.source = Rect(0, 0, 4, 4);
        command.clip = clip;
        command.layer = layer;
        queue.submit(command);
    };
    REQUIRE(queue.batches().empty());
    add(a, false, {}, 0);
    add(a, false, {}, 1); // A layer change alone does not break a batch.
    add(b, false, {}, 1);
    add(a, false, {}, 1); // The same texture again must stay above b.
    add(a, true, {}, 1);
    add(a, true, Rect(0, 0, 9, 9), 1);
    add(a, true, Rect(0, 0, 9, 9), 1);
    add(a, true, Rect(0, 0, 9, 8), 1);
    queue.sort();
    const auto batches = queue.batches();
    const std::size_t counts[] = {2, 1, 1, 1, 2, 1};
    REQUIRE(batches.size() == std::size(counts));
    std::size_t next = 0;
    for (std::size_t i = 0; i < batches.size(); ++i) {
        REQUIRE(batches[i].first == next);
        REQUIRE(batches[i].count == counts[i]);
        for (std::size_t j = 0; j < batches[i].count; ++j, ++next)
            REQUIRE(queue.commands()[next].destination.getX() == next);
    }
    REQUIRE(next == queue.commands().size());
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

TEST_CASE("Visible area follows the camera, zoom and view", "[graphics][camera]") {
    ClipRecorder renderer; // 800 x 450 output
    RenderingServer server(renderer);
    const auto check = [&](float x, float y, float width, float height) {
        const Rect area = server.visibleArea();
        REQUIRE(area.getX() == x);
        REQUIRE(area.getY() == y);
        REQUIRE(area.getWidth() == width);
        REQUIRE(area.getHeight() == height);
        REQUIRE(area.getAnchor().getX() == 0);
    };
    server.setLogicalSize(400, 200);
    server.beginFrame();
    check(0, 0, 400, 200);
    server.beginView(Camera{{1000, 500}, 2, {0.5f, 0.5f}});
    check(900, 450, 200, 100);
    // Half of the screen shows half as much, wherever that half is.
    server.beginView(Camera{{1000, 500}, 1, {0.5f, 0.5f}}, Rect(200, 0, 200, 200));
    check(900, 400, 200, 200);
    server.endFrame();
}

TEST_CASE("Mirroring reaches the driver and does not split a batch", "[graphics]") {
    class BatchRecorder : public ClipRecorder {
    public:
        std::vector<bool> flips;
        void renderBatch(const DrawCommand* commands, std::size_t count) override {
            for (std::size_t i = 0; i < count; ++i) flips.push_back(commands[i].flipX);
        }
    } renderer;
    RenderingServer server(renderer);
    const TexturePtr texture = std::make_shared<TestTexture>();
    auto command = quadAt(texture, Rect(0, 0, 8, 8));
    server.beginFrame();
    server.submit(command);
    command.flipX = true;
    server.submit(command);
    server.endFrame();
    REQUIRE(renderer.flips == std::vector<bool>{false, true});
    REQUIRE(server.statistics().batches == 1);
}
