#!/bin/sh
# ---------------------------------------------------------------------------
# The entry point of the editor in the container.
#
# The editor is a program with a window, so it needs a screen. When the
# container is given the screen of the host -- the socket of the system
# windowing of X11 is mounted and DISPLAY is set -- that screen is used and
# the window of the editor appears on the screen of the user. Otherwise a
# virtual screen is made, so that the editor starts, keeps running and its
# log can be read from the terminal of the container.
#
# The first word that is given to the container is the folder that is open
# in the editor. When it is not given, the folder of the work is used.
# ---------------------------------------------------------------------------
set -eu

EDITOR=/opt/vrutti/vrutti
WORKSPACE="${VRUTTI_WORKSPACE:-/workspace}"

folder="${1:-}"
if [ -z "$folder" ] && [ -d "$WORKSPACE" ]; then
    folder="$WORKSPACE"
fi

# The screen of the host is a socket in this folder. The name of the screen
# is the number of it, with a colon in front.
host_screen=0
if [ -n "${DISPLAY:-}" ]; then
    host_screen="${DISPLAY#:}"
    host_screen="${host_screen%%.*}"
fi

if [ -n "${DISPLAY:-}" ] && [ -S "/tmp/.X11-unix/${host_screen}" ]; then
    echo "[Container] Using the screen of the host: ${DISPLAY}"
    if [ -n "$folder" ]; then
        exec "$EDITOR" "$folder"
    fi
    exec "$EDITOR"
fi

echo "[Container] No screen of the host: a virtual one is made."
if [ -n "$folder" ]; then
    exec xvfb-run -a --server-args="-screen 0 1280x800x24" "$EDITOR" "$folder"
fi
exec xvfb-run -a --server-args="-screen 0 1280x800x24" "$EDITOR"
