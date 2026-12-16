#!/bin/sh
set -eu
ROOT="$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)"
SRC="$ROOT/Pong_Master/Core/Src/pong_app"
gcc -std=c99 -Wall -Wextra -Werror \
  -I"$SRC" -I"$ROOT/Pong_Master/Core/Inc" \
  "$ROOT/tests/test_core.c" \
  "$SRC/protocol.c" "$SRC/input_filter.c" "$SRC/game_engine.c" \
  -o /tmp/pong_f446re_core_tests
/tmp/pong_f446re_core_tests
