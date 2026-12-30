#include <pybind11/embed.h>
#include "../instance.h"

namespace retronomicon::scripting::detail {
namespace {
namespace py = pybind11;

// All script operations, including destruction, run on the game thread.
struct PythonInstance final : Instance {
    py::dict globals;
    py::object onUpdate, onEvent;

    py::object callback(const char* name) {
        if (!globals.contains(name)) return {};
        py::object value = globals[name];
        if (!PyCallable_Check(value.ptr()))
            throw std::runtime_error(std::string(name) + " must be a function");
        return value;
    }

    PythonInstance(const std::string& path, const Owner& owner) {
        auto self = py::module_::import("types").attr("SimpleNamespace")();
        bindEntity(owner, [&](const char* name, auto function) {
            self.attr(name) = py::cpp_function(function);
        });
        globals["self"] = self;
        globals["__name__"] = "__main__";
        globals["__file__"] = path;
        py::eval_file(path, globals, globals);
        auto start = callback("onStart");
        onUpdate = callback("onUpdate");
        onEvent = callback("onEvent");
        if (start) start();
    }

    void update(float dt) override {
        if (onUpdate) onUpdate(dt);
    }

    void event(const std::string& name) override {
        if (onEvent) onEvent(name);
    }
};
}

std::unique_ptr<Instance> createInstance(const std::string& path, const Owner& owner) {
    // Initialize before constructing any Python objects and keep imports shared.
    static py::scoped_interpreter runtime(false);
    return std::make_unique<PythonInstance>(path, owner);
}

} // namespace retronomicon::scripting::detail
