# Cross-build for ARM64 handhelds against glibc 2.31 and run the results with QEMU.
FROM debian:11@sha256:6f519a81440354a85eb592c5f32109ab80605f6b892455983a6f618bf87fabe9
# Debian 11 is out of support and its mirrors have dropped packages. Use the dated
# snapshot listed in the image. Signatures are still checked, only expiry is not.
RUN sed -i -e '/^deb /d' -e 's/^# deb /deb /' /etc/apt/sources.list \
    && printf 'Acquire::Check-Valid-Until "false";\nAcquire::Retries "5";\n' > /etc/apt/apt.conf.d/99snapshot \
    && apt-get update \
    && apt-get install -y --no-install-recommends \
        binutils cmake crossbuild-essential-arm64 g++ make qemu-user \
    && rm -rf /var/lib/apt/lists/*
