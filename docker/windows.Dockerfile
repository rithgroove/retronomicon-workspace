# Cross-build for 64-bit Windows with MinGW-w64 and run the results with Wine.
# Wine draws Direct3D 11 through Mesa's software OpenGL on a virtual display.
FROM debian:trixie-slim
RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        cmake g++-mingw-w64-x86-64-posix libgl1-mesa-dri make wine wine64 xvfb \
    && rm -rf /var/lib/apt/lists/*
