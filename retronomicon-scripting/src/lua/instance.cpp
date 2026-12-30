#include "../instance.h"
#define SOL_ALL_SAFETIES_ON 1
#include <sol/sol.hpp>

namespace retronomicon::scripting::detail {
namespace {
void check(const sol::protected_function_result& result) {
    if (!result.valid()) {
        sol::error error = result;
        throw std::runtime_error(error.what());
    }
}

struct LuaInstance final : Instance {
    sol::state lua;
    sol::protected_function onUpdate, onEvent;

    sol::protected_function callback(const char* name) {
        sol::object value = lua.globals().raw_get<sol::object>(name);
        if (!value.valid()) return {};
        if (value.get_type() != sol::type::function)
            throw std::runtime_error(std::string(name) + " must be a function");
        return value.as<sol::protected_function>();
    }

    LuaInstance(const std::string& path, const Owner& owner) {
        lua.open_libraries(sol::lib::base, sol::lib::math, sol::lib::string, sol::lib::table, sol::lib::utf8);
        lua["dofile"] = sol::nil;
        lua["loadfile"] = sol::nil;
        auto self = lua.create_named_table("self");
        bindEntity(owner, [&](const char* name, auto function) {
            self.set_function(name, function);
        });
        check(lua.safe_script_file(path, sol::script_pass_on_error, sol::load_mode::text));
        auto start = callback("onStart");
        onUpdate = callback("onUpdate");
        onEvent = callback("onEvent");
        if (start.valid()) check(start());
    }

    void update(float dt) override {
        if (onUpdate.valid()) check(onUpdate(dt));
    }

    void event(const std::string& name) override {
        if (onEvent.valid()) check(onEvent(name));
    }
};
}

std::unique_ptr<Instance> createInstance(const std::string& path, const Owner& owner) {
    return std::make_unique<LuaInstance>(path, owner);
}

} // namespace retronomicon::scripting::detail
