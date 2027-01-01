#!/usr/bin/env bash
set -Eeuo pipefail

ROOT=/app
MUD_DIR="$ROOT/source/upstream"
NEOLITH="$ROOT/source/upstream/neolith/out/build/linux/src/RelWithDebInfo/neolith"
MUD_PID=""
WEB_PID=""
PERSIST_PID=""

shutdown() {
  trap - TERM INT
  [[ -n "$WEB_PID" ]] && kill "$WEB_PID" 2>/dev/null || true
  [[ -n "$MUD_PID" ]] && kill "$MUD_PID" 2>/dev/null || true
  [[ -n "$WEB_PID" ]] && wait "$WEB_PID" 2>/dev/null || true
  [[ -n "$MUD_PID" ]] && wait "$MUD_PID" 2>/dev/null || true
  # Neolith 已停止並完成收尾後，持久化程序才執行最後一次快照。
  [[ -n "$PERSIST_PID" ]] && kill "$PERSIST_PID" 2>/dev/null || true
  [[ -n "$PERSIST_PID" ]] && wait "$PERSIST_PID" 2>/dev/null || true
}
trap shutdown TERM INT

if [[ ! -x "$NEOLITH" ]]; then
  echo "ERROR: Neolith executable not found: $NEOLITH" >&2
  exit 1
fi

cd "$ROOT"
echo "Restoring player data from Neon before Neolith starts"
python3 "$ROOT/tools/neon_player_persistence.py" restore

cd "$MUD_DIR"
echo "Starting Neolith on 127.0.0.1:${MUD_PORT:-4001}"
"$NEOLITH" -f neolith.conf &
MUD_PID=$!

ready=0
for _ in $(seq 1 60); do
  if ! kill -0 "$MUD_PID" 2>/dev/null; then
    echo "ERROR: Neolith exited before opening its port." >&2
    wait "$MUD_PID" || true
    exit 1
  fi
  if python3 -c 'import os,socket,sys; s=socket.socket(); s.settimeout(.5); r=s.connect_ex((os.getenv("MUD_HOST","127.0.0.1"),int(os.getenv("MUD_PORT","4001")))); s.close(); sys.exit(0 if r==0 else 1)'; then
    ready=1
    break
  fi
  sleep 2
done
if [[ "$ready" != 1 ]]; then
  echo "ERROR: Neolith did not become ready on ${MUD_HOST:-127.0.0.1}:${MUD_PORT:-4001}" >&2
  exit 1
fi

echo "Starting Neon player persistence worker"
python3 "$ROOT/tools/neon_player_persistence.py" sync &
PERSIST_PID=$!

cd "$ROOT/server"
echo "Starting ES2 WebMUD bridge on 0.0.0.0:${PORT:-10000}"
node index.js &
WEB_PID=$!

set +e
wait -n "$MUD_PID" "$WEB_PID" "$PERSIST_PID"
status=$?
set -e
echo "A required process exited (status=$status); stopping container."
shutdown
exit "$status"
