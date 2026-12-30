#pragma once

#include "retronomicon/component/component.h"
#include <memory>
#include <string>

namespace retronomicon::scripting {

namespace detail { struct Instance; }

// One script instance per entity. Its interpreter never owns the entity.
class ScriptComponent final : public component::Component {
public:
    explicit ScriptComponent(std::string path);
    ~ScriptComponent() override;

    void start() override;
    void update(float dt) override;
    void onEvent(const std::string& name);

    bool isEnabled() const { return enabled && error.empty(); }
    void setEnabled(bool value) { enabled = value; }
    const std::string& lastError() const { return error; }

private:
    std::unique_ptr<detail::Instance> instance;
    std::string path;
    std::string error;
    bool enabled = true;

    void fail(const std::string& message);
};

} // namespace retronomicon::scripting
