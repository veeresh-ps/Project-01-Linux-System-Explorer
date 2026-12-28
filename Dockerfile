# EFA Project 01 development environment
# Start with a stable Ubuntu LTS userspace; keep the image intentionally small.
FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        build-essential \
        ca-certificates \
        clang \
        cmake \
        file \
        gdb \
        git \
        iproute2 \
        less \
        make \
        procps \
        python3 \
        strace \
        util-linux \
    && rm -rf /var/lib/apt/lists/*

# Dev Containers uses this non-root account for normal development.
RUN useradd --create-home --shell /bin/bash --uid 1000 vscode

COPY tools/efa /usr/local/bin/efa
RUN chmod 0755 /usr/local/bin/efa

WORKDIR /workspaces/linux-system-explorer
USER vscode

CMD ["bash"]
