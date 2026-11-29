#!/bin/sh
set -eu
engine_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
cd "$engine_dir"
export GDK_BACKEND=x11
export SDL_VIDEO_DRIVER=x11
log_dir="${XDG_CACHE_HOME:-$HOME/.cache}/blastgfx"
mkdir -p "$log_dir"
if [ ! -x "$engine_dir/build/blastgfx_editor" ]; then
    notify-send "BlastGFX" "The engine needs to be rebuilt before it can open." 2>/dev/null || true
    exit 1
fi
exec "$engine_dir/build/blastgfx_editor" "$engine_dir/Games/BattleDroids" >"$log_dir/editor.log" 2>&1
