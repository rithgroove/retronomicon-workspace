#include "game.h"

#include "../common/run_game.h"

#include <filesystem>
#include <iostream>
#include <string_view>

namespace {

// An installed game has its files next to the program. A build uses the source tree.
conversation_example::Files findFiles(const char* program) {
    const auto folder = std::filesystem::absolute(program).parent_path();
    if (std::filesystem::exists(folder / "story")) {
        return {folder.string(), (folder / "story").string()};
    }
    return {EXAMPLE_ROOT, EXAMPLE_STORIES};
}

} // namespace

int main(int argc, char** argv) {
    const auto files = findFiles(argv[0]);
    std::string scene = "splash";
    if (argc > 1 && std::string_view(argv[1]) == "--story") {
        if (argc < 3 || (std::string_view(argv[2]) != "scoop" && std::string_view(argv[2]) != "interview")) {
            std::cerr << "usage: conversation-example --story scoop|interview [--fullscreen] [--once]\n";
            return 1;
        }
        scene = argv[2];
        argc -= 2;
        argv += 2;
    }
    return example::runGame(argc, argv, "conversation-example", "The Scoop",
                            files.root + "/asset/font/manaspc.ttf", conversation_example::fontSize,
                            [&](const auto& engine, const auto& textures, const auto& font) {
                                conversation_example::setup(engine, textures, font, files, scene);
                            });
}
