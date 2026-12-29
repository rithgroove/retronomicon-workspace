#include "game.h"

#include "../common/run_game.h"

#include <filesystem>

namespace {

// An installed game has its files next to the program. A build uses the source tree.
rooftop_scoop::Files findFiles(const char* program) {
    const auto folder = std::filesystem::absolute(program).parent_path();
    if (std::filesystem::exists(folder / "story")) {
        return {folder.string(), (folder / "story").string(), folder.string()};
    }
    return {EXAMPLE_ROOT, EXAMPLE_STORIES, EXAMPLE_ROOFTOPS};
}

} // namespace

int main(int argc, char** argv) {
    auto files = findFiles(argv[0]);
    // Next to the program, in a build as well.
    files.controls = (std::filesystem::absolute(argv[0]).parent_path() / "controls.json").string();
    return example::runGame(argc, argv, "rooftop-scoop", "Rooftop Scoop",
                            files.root + "/asset/font/manaspc.ttf", rooftop_scoop::fontSize,
                            [&](const auto& engine, const auto& textures, const auto& font) {
                                rooftop_scoop::setup(engine, textures, font, files);
                            });
}
