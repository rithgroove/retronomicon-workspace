#include "retronomicon/conversation/character_loader.h"
#include "retronomicon/conversation/conversation_loader.h"
#include "retronomicon/conversation/conversation_state.h"

#include <iostream>
#include <stdexcept>
#include <string>
#include <unordered_set>

namespace {

// The default speakers are optional, because any story file can be passed in.
retronomicon::conversation::CharacterMap loadCharacters() {
    try {
        return retronomicon::conversation::CharacterLoader::loadCatalog(
            RETRONOMICON_CHARACTER_CATALOG, RETRONOMICON_ASSET_ROOT);
    } catch (const std::exception& error) {
        std::cerr << "conversation-console: no portraits: " << error.what() << "\n";
        return {};
    }
}

void printTraversal(const retronomicon::conversation::ConversationDocument& document,
                    const retronomicon::conversation::CharacterMap& characters) {
    retronomicon::conversation::ConversationState state(document);
    std::unordered_set<std::string> visited;
    while (const auto* node = state.current()) {
        if (!visited.insert(node->id).second) {
            std::cout << "[loop detected at " << node->id << "]\n";
            return;
        }

        const auto speaker = characters.find(node->speaker);
        const auto* portrait = speaker == characters.end()
            ? nullptr
            : speaker->second.findPortrait(node->expression);

        std::cout << node->id << ": ";
        if (!node->speaker.empty()) {
            std::cout << node->speaker;
        } else {
            std::cout << "narrator";
        }

        if (!node->expression.empty()) {
            std::cout << " (" << node->expression << ")";
        }

        if (!node->background.empty()) {
            std::cout << " [" << node->background << "]";
        }

        if (portrait) {
            std::cout << " <" << portrait->image << " at " << portrait->x << "," << portrait->y << ">";
        }

        std::cout << "\n  " << node->text << "\n";

        if (!node->choices.empty()) {
            std::cout << "  choices:\n";
            for (std::size_t i = 0; i < node->choices.size(); ++i) {
                std::cout << "    " << i << ": " << node->choices[i].text
                          << " -> " << node->choices[i].next << "\n";
            }
            state.choose(0);
        } else if (node->next) {
            state.advance();
        } else {
            return;
        }
    }
}

} // namespace

int main(int argc, char** argv) {
    const std::string path = argc > 1
        ? argv[1]
        : RETRONOMICON_DEFAULT_CONVERSATION_PATH;

    try {
        const auto document = retronomicon::conversation::ConversationLoader::loadFromFile(path);
        const auto issues = document.validate();
        if (!issues.empty()) {
            throw std::runtime_error(issues.front().message);
        }
        printTraversal(document, loadCharacters());
    } catch (const std::exception& error) {
        std::cerr << "conversation-console: " << error.what() << "\n";
        return 1;
    }

    return 0;
}
