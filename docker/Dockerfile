FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential \
        ffmpeg \
        python3 \
        python3-dev \
        python3-pip \
        python3-venv \
        innoextract \
        wget \
        xz-utils \
        ca-certificates \
    && rm -rf /var/lib/apt/lists/*

# Zig 0.13.0 (pinned: 0.14.1 exceeds this project's IWRAM budget per docs/BUILDING.md)
RUN wget -q https://ziglang.org/download/0.13.0/zig-linux-x86_64-0.13.0.tar.xz -O /tmp/zig.tar.xz \
    && tar -xf /tmp/zig.tar.xz -C /opt \
    && mv /opt/zig-linux-x86_64-0.13.0 /opt/zig \
    && rm /tmp/zig.tar.xz

ENV PATH="/opt/zig:${PATH}"

# Arm GNU Toolchain 14.2.rel1: Ubuntu 24.04's apt package is only 13.2.1,
# which emits __gnu_thumb1_case_sqi calls from the DRED06 save driver that
# Zig's -nostdlib final link cannot resolve. BUILDING.md requires 14.2.1.
RUN wget -q https://developer.arm.com/-/media/Files/downloads/gnu/14.2.rel1/binrel/arm-gnu-toolchain-14.2.rel1-x86_64-arm-none-eabi.tar.xz -O /tmp/arm-gnu.tar.xz \
    && tar -xf /tmp/arm-gnu.tar.xz -C /opt \
    && mv /opt/arm-gnu-toolchain-14.2.rel1-x86_64-arm-none-eabi /opt/arm-gnu-toolchain \
    && rm /tmp/arm-gnu.tar.xz

ENV PATH="/opt/arm-gnu-toolchain/bin:${PATH}"

RUN python3 -m venv /opt/venv
ENV PATH="/opt/venv/bin:${PATH}"

COPY requirements-assets.txt /tmp/requirements-assets.txt
RUN pip install --no-cache-dir -r /tmp/requirements-assets.txt

WORKDIR /src
