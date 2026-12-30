ticks = 0


def onStart():
    assert self.name()
    self.setRotation(self.rotation() + 15)


def onUpdate(dt):
    global ticks
    ticks += 1
    x, y = self.position()
    self.setPosition(x + 8 * dt, y + ticks)


def onEvent(name):
    if name == "toggle":
        self.setVisible(not self.visible())
    if name == "fail":
        raise RuntimeError("event failed")
