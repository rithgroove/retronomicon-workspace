#include "retronomicon/scripting/script_component.h"
#include "instance.h"
#include <iostream>

namespace retronomicon::scripting {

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
        instance = detail::createInstance(path, owner);
    } catch (const std::exception& e) {
        fail(e.what());
    }
}

void ScriptComponent::update(float dt) {
    if (!isEnabled() || owner.expired()) return;
    if (!instance) start();
    if (!instance) return;
    try {
        instance->update(dt);
    } catch (const std::exception& e) {
        fail(e.what());
    }
}

void ScriptComponent::onEvent(const std::string& name) {
    if (!isEnabled() || owner.expired()) return;
    if (!instance) start();
    if (!instance) return;
    try {
        instance->event(name);
    } catch (const std::exception& e) {
        fail(e.what());
    }
}

} // namespace retronomicon::scripting
