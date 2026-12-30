#pragma once

#include "retronomicon/component/transform_component.h"
#include "retronomicon/entity/entity.h"
#include <cmath>
#include <memory>
#include <stdexcept>
#include <tuple>

namespace retronomicon::scripting::detail {
using Owner = std::weak_ptr<entity::Entity>;

inline std::shared_ptr<entity::Entity> requireOwner(const Owner& owner) {
    auto entity = owner.lock();
    if (!entity) throw std::runtime_error("Script owner expired");
    return entity;
}

inline std::shared_ptr<component::TransformComponent> transform(const Owner& owner) {
    auto result = requireOwner(owner)->getComponent<component::TransformComponent>();
    if (!result) throw std::runtime_error("Script requires a TransformComponent");
    return result;
}

template<class Bind>
void bindEntity(const Owner& owner, Bind bind) {
    bind("name", [owner]() -> std::string { return requireOwner(owner)->getName(); });
    bind("position", [owner]() {
        const auto p = transform(owner)->getPosition();
        return std::make_tuple(p.x, p.y);
    });
    bind("setPosition", [owner](float x, float y) {
        if (!std::isfinite(x) || !std::isfinite(y)) throw std::runtime_error("Invalid position");
        transform(owner)->setPosition(x, y);
    });
    bind("rotation", [owner]() { return transform(owner)->getRotation(); });
    bind("setRotation", [owner](float degrees) {
        if (!std::isfinite(degrees)) throw std::runtime_error("Invalid rotation");
        transform(owner)->setRotation(degrees);
    });
    bind("visible", [owner]() { return requireOwner(owner)->isVisible(); });
    bind("setVisible", [owner](bool visible) {
        auto entity = requireOwner(owner);
        if (visible) entity->setVisible();
        else entity->setInvisible();
    });
}

struct Instance {
    virtual ~Instance() = default;
    virtual void update(float dt) = 0;
    virtual void event(const std::string& name) = 0;
};

std::unique_ptr<Instance> createInstance(const std::string& path, const Owner& owner);

} // namespace retronomicon::scripting::detail
