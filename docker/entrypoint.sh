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

# The screen of the host is a socket in this folder. The name of the socket
# is the number of the screen with an "X" in front of it: the screen of the
# first one is "/tmp/.X11-unix/X0".
host_screen=0
if [ -n "${DISPLAY:-}" ]; then
    host_screen="${DISPLAY#:}"
    host_screen="${host_screen%%.*}"
fi

if [ -n "${DISPLAY:-}" ] && [ -S "/tmp/.X11-unix/X${host_screen}" ]; then
    echo "[Container] Using the screen of the host: ${DISPLAY}"
    if [ -n "$folder" ]; then
        exec "$EDITOR" "$folder"
    fi
    exec "$EDITOR"
fi

# ---------------------------------------------------------------------------
# The virtual screen
#
# The screen is made here and not by `xvfb-run`.
#
# `xvfb-run` waits for Xvfb to say that it is ready by sending a signal to
# the shell that started it, and the signal is sometimes lost: the shell
# waits for ever, the screen is up, the editor is never started, and the
# container says nothing at all. The screen is therefore started here, and
# the entry point waits for the socket of it to be there -- the socket is
# the thing that the editor connects to, so it is the thing that has to be
# waited for.
#
# The screen listens on the socket of the system and on nothing else, so it
# cannot be reached from outside of the container.
# ---------------------------------------------------------------------------
echo "[Container] No screen of the host: a virtual one is made."

screen_number="${VRUTTI_SCREEN_NUMBER:-99}"
# The lock of a screen that is already taken is left behind by a screen that
# died. It is removed, so that the number can be used again.
rm -f "/tmp/.X${screen_number}-lock"

Xvfb ":${screen_number}" -screen 0 1280x800x24 -nolisten tcp &
screen_pid=$!

# The screen is given a moment to die, so that the message says what went
# wrong and not only that the editor did not come.
screen_ready=0
tries=150
while [ "$tries" -gt 0 ]; do
    # The socket of the screen is named with an "X" in front of the number:
    # the screen of the first one is "/tmp/.X11-unix/X0".
    if [ -S "/tmp/.X11-unix/X${screen_number}" ]; then
        screen_ready=1
        break
    fi
    if ! kill -0 "$screen_pid" 2>/dev/null; then
        break
    fi
    tries=$((tries - 1))
    sleep 0.1
done

if [ "$screen_ready" -ne 1 ]; then
    echo "[Container] The virtual screen did not come up."
    kill "$screen_pid" 2>/dev/null || true
    exit 1
fi

echo "[Container] The virtual screen is ready on :${screen_number}."

# The editor takes the place of the entry point, so that the signal that
# stops the container reaches the editor itself and not the shell. The
# screen is stopped with the container.
if [ -n "$folder" ]; then
    DISPLAY=":${screen_number}" exec "$EDITOR" "$folder"
fi
DISPLAY=":${screen_number}" exec "$EDITOR"
