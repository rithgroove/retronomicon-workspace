#include "retronomicon/component/transform_component.h"
#include "retronomicon/scene/scene.h"
#include "retronomicon/scripting/script_component.h"
#include "retronomicon/scripting/script_system.h"
#include <catch2/catch_test_macros.hpp>

namespace {
using namespace retronomicon;
using component::TransformComponent;
using scripting::ScriptComponent;
using scripting::ScriptSystem;

TEST_CASE("Scripts start once and keep per-entity state in the scene", "[scripting]") {
    auto root = std::make_shared<scene::Scene>("root");
    root->addSystem(std::make_unique<ScriptSystem>());
    auto child = std::make_shared<entity::Entity>("child");
    root->addChildEntity(child);
    auto first = root->addComponent<TransformComponent>();
    auto second = child->addComponent<TransformComponent>();
    auto script = root->addComponent<ScriptComponent>(SCRIPT_FIXTURES "actor" SCRIPT_EXT);
    auto other = child->addComponent<ScriptComponent>(SCRIPT_FIXTURES "actor" SCRIPT_EXT);
    root->start();
    root->start();
    REQUIRE(script->lastError().empty());
    REQUIRE(first->getRotation() == 15);
    REQUIRE(second->getRotation() == 15);
    root->update(0.25f);
    REQUIRE(first->getPosition().x == 2);
    REQUIRE(first->getPosition().y == 1);
    REQUIRE(second->getPosition().y == 1);
    other->setEnabled(false);
    root->update(0.5f);
    ScriptSystem::broadcastEvent(root, "toggle");
    REQUIRE_FALSE(root->isVisible());
    REQUIRE(child->isVisible());
    REQUIRE(first->getPosition().y == 3);
    REQUIRE(second->getPosition().y == 1);
    other->setEnabled(true);
    root->update(0.25f);
    REQUIRE(second->getPosition().y == 3);
    ScriptSystem::broadcastEvent(child, "toggle");
    REQUIRE_FALSE(child->isVisible());
    REQUIRE_FALSE(root->isVisible());
}

TEST_CASE("Script load and callback errors disable only the failing component", "[scripting]") {
    auto root = std::make_shared<scene::Scene>("root");
    root->addSystem(std::make_unique<ScriptSystem>());
    auto child = std::make_shared<entity::Entity>("child");
    root->addChildEntity(child);
    auto transform = child->addComponent<TransformComponent>();
    auto working = child->addComponent<ScriptComponent>(SCRIPT_FIXTURES "actor" SCRIPT_EXT);
    std::string file, message;
    SECTION("missing file") { file = "missing" SCRIPT_EXT; message = "missing" SCRIPT_EXT; }
    SECTION("invalid callback") { file = "invalid" SCRIPT_EXT; message = "onStart"; }
    SECTION("missing transform") { file = "actor" SCRIPT_EXT; message = "TransformComponent"; }
    SECTION("update failure") { file = "broken" SCRIPT_EXT; message = "update failed"; }
    auto bad = root->addComponent<ScriptComponent>(SCRIPT_FIXTURES + file);
    root->start();
    root->update(1);
    REQUIRE_FALSE(bad->isEnabled());
    REQUIRE(bad->lastError().find(message) != std::string::npos);
    root->update(1);
    REQUIRE(working->isEnabled());
    REQUIRE(transform->getPosition().x == 16);
    working->onEvent("fail");
    REQUIRE_FALSE(working->isEnabled());
    REQUIRE(working->lastError().find("event failed") != std::string::npos);
}

TEST_CASE("Script bindings release the owner and ignore expired entities", "[scripting]") {
    auto actor = std::make_shared<entity::Entity>("actor");
    std::weak_ptr<entity::Entity> weak = actor;
    actor->addComponent<TransformComponent>();
    auto script = actor->addComponent<ScriptComponent>(SCRIPT_FIXTURES "actor" SCRIPT_EXT);
    actor->start();
    actor.reset();
    REQUIRE(weak.expired());
    script->update(1);
    script->onEvent("fail");
    REQUIRE(script->lastError().empty());
}
}
