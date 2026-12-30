#include "retronomicon/scripting/script_component.h"
#include "retronomicon/component/transform_component.h"
#define SOL_ALL_SAFETIES_ON 1
#include <sol/sol.hpp>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <tuple>

namespace retronomicon::scripting {
namespace {
using Owner = std::weak_ptr<entity::Entity>;

std::shared_ptr<entity::Entity> requireOwner(const Owner& owner) {
    auto entity = owner.lock();
    if (!entity) throw std::runtime_error("Script owner expired");
    return entity;
}

std::shared_ptr<component::TransformComponent> transform(const Owner& owner) {
    auto result = requireOwner(owner)->getComponent<component::TransformComponent>();
    if (!result) throw std::runtime_error("Script requires a TransformComponent");
    return result;
}

void bindEntity(sol::state& lua, const Owner& owner) {
    auto self = lua.create_named_table("self");
    self.set_function("name", [owner]() -> std::string { return requireOwner(owner)->getName(); });
    self.set_function("position", [owner]() {
        const auto p = transform(owner)->getPosition();
        return std::make_tuple(p.x, p.y);
    });
    self.set_function("setPosition", [owner](float x, float y) {
        if (!std::isfinite(x) || !std::isfinite(y)) throw std::runtime_error("Invalid position");
        transform(owner)->setPosition(x, y);
    });
    self.set_function("rotation", [owner]() { return transform(owner)->getRotation(); });
    self.set_function("setRotation", [owner](float degrees) {
        if (!std::isfinite(degrees)) throw std::runtime_error("Invalid rotation");
        transform(owner)->setRotation(degrees);
    });
    self.set_function("visible", [owner]() { return requireOwner(owner)->isVisible(); });
    self.set_function("setVisible", [owner](bool visible) {
        auto entity = requireOwner(owner);
        if (visible) entity->setVisible();
        else entity->setInvisible();
    });
}

void check(const sol::protected_function_result& result) {
    if (!result.valid()) {
        sol::error error = result;
        throw std::runtime_error(error.what());
    }
}
}

struct ScriptComponent::Instance {
    sol::state lua;
    sol::protected_function update, event;

    sol::protected_function callback(const char* name) {
        sol::object value = lua.globals().raw_get<sol::object>(name);
        if (!value.valid()) return {};
        if (value.get_type() != sol::type::function)
            throw std::runtime_error(std::string(name) + " must be a function");
        return value.as<sol::protected_function>();
    }

    Instance(const std::string& path, const Owner& owner) {
        lua.open_libraries(sol::lib::base, sol::lib::math, sol::lib::string, sol::lib::table, sol::lib::utf8);
        lua["dofile"] = sol::nil;
        lua["loadfile"] = sol::nil;
        bindEntity(lua, owner);
        check(lua.safe_script_file(path, sol::script_pass_on_error, sol::load_mode::text));
        auto start = callback("onStart");
        update = callback("onUpdate");
        event = callback("onEvent");
        if (start.valid()) check(start());
    }
};

ScriptComponent::ScriptComponent(std::string path) : path(std::move(path)) {}
ScriptComponent::~ScriptComponent() = default;

void ScriptComponent::fail(const std::string& message) {
    error = path + ": " + message;
    instance.reset();
    std::cerr << error << '\n';
}

void ScriptComponent::start() {
    if (instance || !isEnabled() || owner.expired()) return;
    try {
        instance = std::make_unique<Instance>(path, owner);
    } catch (const std::exception& e) {
        fail(e.what());
    }
}

void ScriptComponent::update(float dt) {
    if (!isEnabled() || owner.expired()) return;
    if (!instance) start();
    if (!instance || !instance->update.valid()) return;
    try {
        check(instance->update(dt));
    } catch (const std::exception& e) {
        fail(e.what());
    }
}

void ScriptComponent::onEvent(const std::string& name) {
    if (!isEnabled() || owner.expired()) return;
    if (!instance) start();
    if (!instance || !instance->event.valid()) return;
    try {
        check(instance->event(name));
    } catch (const std::exception& e) {
        fail(e.what());
    }
}

} // namespace retronomicon::scripting
