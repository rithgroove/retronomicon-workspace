# Lua gameplay scripts

Use the workspace with CMake 3.18+, a C compiler and a C++17 compiler.
Selecting Lua downloads Lua 5.4.8 and the sol2 3.5.0 headers on first
configuration. The module [pins both archives by SHA-256](CMakeLists.txt).
For offline builds, set `FETCHCONTENT_SOURCE_DIR_RETRO_LUA` and
`FETCHCONTENT_SOURCE_DIR_RETRO_SOL2` to their unpacked source directories.
The default `NONE` configuration skips both dependencies.

From the workspace root, run

```sh
cmake -S . -B build-lua -DRETRONOMICON_SCRIPTING_BACKEND=LUA
cmake --build build-lua --target scripting-console retronomicon-scripting-tests
./build-lua/bin/scripting-console
```

The [console example](../examples/scripting-console/main.cpp) loads
[move.lua](../asset/scripting/move.lua). It advances a player twice, sends
`reverse`, then advances twice more. The expected X positions are 10, 20,
30, 20 and 10. Pass a different Lua file as the first command-line argument
to test it with the same sequence.

## Attach a script

Link your game to `Retronomicon::Scripting` or `Retronomicon::Lua`.
Include `retronomicon/scripting/script_component.h` and
`retronomicon/scripting/script_system.h` alongside the scene and transform
headers. Register one system per scene and attach the component before
starting the scene.

```cpp
using namespace retronomicon;
auto world = std::make_shared<scene::Scene>("level");
world->addSystem(std::make_unique<scripting::ScriptSystem>());
auto player = std::make_shared<entity::Entity>("player");
world->addChildEntity(player);
player->addComponent<component::TransformComponent>();
auto script = player->addComponent<scripting::ScriptComponent>("asset/scripting/move.lua");
world->start();
world->update(0.25f);
scripting::ScriptSystem::broadcastEvent(world, "reverse");
```

A script has its own Lua state and can define any of these global functions.
The component resolves callbacks once after loading the file.

| Callback | When it runs |
| --- | --- |
| `onStart()` | Once at scene start, or at the first enabled update or event for a late attachment |
| `onUpdate(dt)` | Each scene update, with elapsed seconds |
| `onEvent(name)` | On `script->onEvent(name)` or a broadcast to the entity's subtree |

Use dot syntax to access the attached entity.

```lua
function onUpdate(dt)
    local x, y = self.position()
    self.setPosition(x + 40 * dt, y)
    self.setRotation(self.rotation() + 90 * dt)
end

function onEvent(name)
    if name == "toggle" then self.setVisible(not self.visible()) end
end
```

`self.name()` returns the entity name. Position and rotation need a
`TransformComponent`. Rotation uses degrees. Visibility does not pause
updates. Call `script->setEnabled(false)` to pause callbacks and
`setEnabled(true)` to resume the same Lua state.

Load errors and callback exceptions disable the affected component and
populate `lastError()`. Recreate the component with a corrected script
to recover. The bindings hold weak entity references.

Use trusted game assets only. Scripts run synchronously with no execution
or memory quota. The driver opens base, math, string, table and UTF-8
libraries and removes `dofile` and `loadfile`. It accepts text scripts only.
