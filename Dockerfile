# syntax=docker/dockerfile:1

# ===========================================================================
# Vrutti IDE -- the whole editor in a container
#
# The image holds the three parts of the editor:
#
#   * the page of the editor, built from TypeScript (the "frontend" stage),
#   * the core of the editor and its window, built from C++ (the "builder"
#     stage),
#   * the program that runs, with the extension host and the tools of the
#     editor (the "runtime" stage).
#
# The editor is a program with a window, so it needs a screen. The image
# brings a virtual one (Xvfb), and it can also use the screen of the host
# when the X11 socket of the host is given to the container.
#
# Build the image:
#
#     docker build -t vrutti-ide .
#
# Run the editor (a virtual screen, the log of the editor is on the
# terminal of the container):
#
#     docker run --rm -v "$PWD:/workspace" vrutti-ide /workspace
#
# Run the tests of the editor:
#
#     docker build --target tests -t vrutti-ide-tests .
#     docker run --rm vrutti-ide-tests
#
# The stage of the editor that runs is the last one of this file, so a
# build without a target gives the editor and not the tests.
#
# The node of the image is the one that runs the extension host. The
# service layer of the host asks node for `module.registerHooks`, which
# node has since 22.15, so the image carries node 22 and not node 20.
# ===========================================================================

ARG NODE_IMAGE=node:22-bookworm-slim
ARG DEBIAN_IMAGE=debian:bookworm-slim

# ---------------------------------------------------------------------------
# The page of the editor
#
# The page is built in its own stage, so that the tools of the page are not
# in the image that runs.
# ---------------------------------------------------------------------------
FROM ${NODE_IMAGE} AS frontend

WORKDIR /page

# The names of the packages are copied first: the install of the packages
# only changes when the names change, so the layer of the install is kept
# when the page itself changes.
COPY src/ui/frontend/package.json src/ui/frontend/package-lock.json ./
RUN npm ci --no-audit --no-fund

COPY src/ui/frontend/ ./
RUN npm run build


# ---------------------------------------------------------------------------
# The editor
#
# The webview of windows is not needed here: the page is drawn by the webkit
# of the system. The libraries of the webkit and of the toolkit of the
# system are the ones the window of the editor needs.
# ---------------------------------------------------------------------------
FROM ${DEBIAN_IMAGE} AS builder

ENV DEBIAN_FRONTEND=noninteractive

# The packages are fetched with a few tries: a name that cannot be resolved
# for a moment is a hiccup of the network, not a reason to fail the build.
RUN apt-get -o Acquire::Retries=5 -o Acquire::http::Timeout=30 update \
    && apt-get -o Acquire::Retries=5 -o Acquire::http::Timeout=30 install -y --no-install-recommends \
        build-essential \
        ca-certificates \
        cmake \
        libgtk-3-dev \
        libwebkit2gtk-4.0-dev \
        ninja-build \
        pkg-config \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /editor

COPY CMakeLists.txt ./
COPY src ./src

RUN cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
    && cmake --build build --parallel "$(nproc)"


# ---------------------------------------------------------------------------
# The editor that runs
# ---------------------------------------------------------------------------
# The tests of the editor
#
# The tests are run in the stage of the build, so that they see the same
# program as the one that runs. The stage needs two more things: the node
# that runs the extension host, and the program of the search.
#
# The stage is used by hand:
#
#     docker build --target tests -t vrutti-ide-tests .
#     docker run --rm vrutti-ide-tests
# ---------------------------------------------------------------------------
FROM builder AS tests

ENTRYPOINT []

# The node of the image that runs: the same program, the same version.
COPY --from=frontend /usr/local/bin/node /usr/local/bin/node

RUN apt-get -o Acquire::Retries=5 -o Acquire::http::Timeout=30 update \
    && apt-get -o Acquire::Retries=5 -o Acquire::http::Timeout=30 install -y --no-install-recommends \
        ripgrep \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /editor

CMD ["ctest", "--test-dir", "build", "--output-on-failure"]


# ---------------------------------------------------------------------------
# The editor that runs
#
# The runtime holds the editor, the node of the system (the extension host
# is a program of node), the program of the search and a virtual screen.
#
# This stage is the last one of the file on purpose: a build without a
# target gives the image of the editor that runs, and not the image of the
# tests.
# ---------------------------------------------------------------------------
FROM ${NODE_IMAGE} AS runtime

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get -o Acquire::Retries=5 -o Acquire::http::Timeout=30 update \
    && apt-get -o Acquire::Retries=5 -o Acquire::http::Timeout=30 install -y --no-install-recommends \
        ca-certificates \
        curl \
        dbus-x11 \
        git \
        libasound2 \
        libgbm1 \
        libgtk-3-0 \
        libwebkit2gtk-4.0-37 \
        ripgrep \
        x11-utils \
        xauth \
        xvfb \
    && rm -rf /var/lib/apt/lists/*

# The place of the editor in the image. The program finds its page, its
# themes and its extension host by its own place, so the tree of the editor
# is kept as it is on the machine.
WORKDIR /opt/vrutti

COPY --from=builder /editor/build/vrutti /opt/vrutti/vrutti

# The plugins of the core are shared libraries that sit next to the editor:
# the editor finds them by its own place.
COPY --from=builder /editor/build/*.so /opt/vrutti/

COPY --from=frontend /page/dist /opt/vrutti/src/ui/frontend/dist
COPY src/ext/ /opt/vrutti/src/ext/

# The extension host is a file that is built, not a file that is written:
# it is not in the tree of the repository, so a build of the image without
# it has no extension host. The editor still runs, and says that the host
# is not there.
RUN if [ ! -f /opt/vrutti/src/ext/exthost/extensionHostProcess.mjs ]; then \
        echo "[Docker] NOTE: the extension host is not in the build context."; \
        echo "[Docker] The editor runs, but no extension can be started."; \
        echo "[Docker] Build it with 'npm run build:exthost' and build the image again."; \
    fi

COPY --chmod=0755 docker/entrypoint.sh /usr/local/bin/vrutti-entrypoint

# The folder of the user and the place of the settings are kept in volumes,
# so that the work and the choices of the user survive the container.
VOLUME ["/workspace", "/root/.vrutti", "/root/.config/Vrutti"]

ENV VRUTTI_WORKSPACE=/workspace \
    VRUTTI_SETTINGS_DIR=/root/.config/Vrutti

ENTRYPOINT ["/usr/local/bin/vrutti-entrypoint"]
CMD []
