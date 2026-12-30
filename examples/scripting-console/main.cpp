#include "retronomicon/component/transform_component.h"
#include "retronomicon/scene/scene.h"
#include "retronomicon/scripting/script_component.h"
#include "retronomicon/scripting/script_system.h"
#include <iostream>

int main(int argc, char** argv) {
    using namespace retronomicon;
    auto world = std::make_shared<scene::Scene>("Lua demo");
    world->addSystem(std::make_unique<scripting::ScriptSystem>());
    auto player = std::make_shared<entity::Entity>("Player");
    world->addChildEntity(player);
    auto transform = player->addComponent<component::TransformComponent>();
    auto script = player->addComponent<scripting::ScriptComponent>(argc > 1 ? argv[1] : SCRIPT_PATH);
    world->start();
    for (int step = 0; step <= 4; ++step) {
        if (step == 3) scripting::ScriptSystem::broadcastEvent(world, "reverse");
        if (step > 0) world->update(0.25f);
        if (!script->lastError().empty()) return 1;
        auto position = transform->getPosition();
        std::cout << player->getName() << " at (" << position.x << ", " << position.y << ")\n";
    }
}
