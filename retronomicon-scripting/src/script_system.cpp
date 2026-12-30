#include "retronomicon/scripting/script_system.h"
#include "retronomicon/scripting/script_component.h"

namespace retronomicon::scripting {
namespace {
template<typename Callback>
void visit(const std::shared_ptr<entity::Entity>& root, const Callback& callback) {
    if (!root) return;
    if (auto script = root->getComponent<ScriptComponent>()) callback(*script);
    for (const auto& child : root->getChildren()) visit(child, callback);
}
}

void ScriptSystem::update(float dt, std::weak_ptr<entity::Entity> root) {
    visit(root.lock(), [dt](ScriptComponent& script) { script.update(dt); });
}

void ScriptSystem::broadcastEvent(std::weak_ptr<entity::Entity> root, const std::string& name) {
    visit(root.lock(), [&](ScriptComponent& script) { script.onEvent(name); });
}

} // namespace retronomicon::scripting
