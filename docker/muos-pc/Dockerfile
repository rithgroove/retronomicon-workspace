# Builds the muOS menu and the demo for x86-64, then runs both. See run-muos-pc.sh.
# The menu needs GCC 14 or newer.
FROM ubuntu:26.04
RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential busybox ca-certificates ccache cmake curl e2fsprogs fdisk file git \
        jq libcurl4-openssl-dev libegl-dev libfreetype-dev libgl1-mesa-dri libgles-dev \
        libharfbuzz-dev libpng-dev libsdl2-dev libsdl2-image-dev libsdl2-mixer-dev \
        libsdl2-ttf-dev libzstd-dev nasm openbox perl pkg-config procps python3 xxd xz-utils \
        zlib1g-dev \
    && rm -rf /var/lib/apt/lists/*
COPY openbox.xml start.sh /opt/muos-pc/
