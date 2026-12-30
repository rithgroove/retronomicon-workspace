#pragma once

#include "retronomicon/system/system.h"

namespace retronomicon::scripting {

class ScriptSystem final : public system::System {
public:
    void update(float dt, std::weak_ptr<entity::Entity> root) override;
    static void broadcastEvent(std::weak_ptr<entity::Entity> root, const std::string& name);
};

} // namespace retronomicon::scripting
