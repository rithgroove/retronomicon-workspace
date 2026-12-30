speed = 40


def onStart():
    self.setPosition(10, 20)


def onUpdate(dt):
    x, y = self.position()
    self.setPosition(x + speed * dt, y)


def onEvent(name):
    global speed
    if name == "reverse":
        speed = -speed
