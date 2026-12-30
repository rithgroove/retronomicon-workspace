local speed = 40

function onStart()
    self.setPosition(10, 20)
end

function onUpdate(dt)
    local x, y = self.position()
    self.setPosition(x + speed * dt, y)
end

function onEvent(name)
    if name == "reverse" then
        speed = -speed
    end
end
