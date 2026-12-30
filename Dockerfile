
# EFA Project 01 - Linux System Explorer
# Cross-platform Ubuntu development environment

FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive
ENV LANG=C.UTF-8

ARG USERNAME=vscode

# Install development and Linux exploration tools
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
        psmisc \
        python3 \
        strace \
        util-linux \
    && rm -rf /var/lib/apt/lists/*

# Create non-root development user.
# Allow Ubuntu to allocate available UID and GID.
RUN set -eux; \
    if ! id "${USERNAME}" >/dev/null 2>&1; then \
        useradd \
            --create-home \
            --user-group \
            --shell /bin/bash \
            "${USERNAME}"; \
    fi

# Install EFA helper command
COPY tools/efa /usr/local/bin/efa
RUN chmod 0755 /usr/local/bin/efa

# Project workspace
WORKDIR /workspaces/linux-system-explorer

# Use non-root account
USER ${USERNAME}

CMD ["bash"]
