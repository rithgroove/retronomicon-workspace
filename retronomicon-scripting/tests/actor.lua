local ticks = 0
function onStart()
    assert(io == nil and os == nil and package == nil and loadfile == nil and dofile == nil)
    assert(self.name() ~= "")
    self.setRotation(self.rotation() + 15)
end

function onUpdate(dt)
    ticks = ticks + 1
    local x, y = self.position()
    self.setPosition(x + 8 * dt, y + ticks)
end

function onEvent(name)
    if name == "toggle" then self.setVisible(not self.visible()) end
    if name == "fail" then error("event failed") end
end
