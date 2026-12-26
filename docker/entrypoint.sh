#!/bin/sh
# Container entrypoint: link the server's state into the /data volume, wait for
# pairing, then keep vidaa_server.py running. `pair` (docker/pair.sh) pauses the
# server through $PAUSE while it holds the TV's single MQTT session.
set -u

DATA="${ALVIDAA_DATA:-/data}"
APP=/app/server
PORT="${PORT:-8765}"
PAUSE=/tmp/alvidaa-pairing
PIDFILE=/tmp/alvidaa-server.pid

mkdir -p "$DATA/keys" "$DATA/iconcache" || {
  echo "alvidaa: cannot write to $DATA; mount a writable volume there" >&2
  exit 1
}
chmod 700 "$DATA/keys" 2>/dev/null || true
# First run: seed config.json with the repo default, then it belongs to the volume.
[ -f "$DATA/config.json" ] || cp "$APP/config.default.json" "$DATA/config.json"

# The server resolves these next to its own file, so link them into the volume.
for name in keys iconcache config.json; do
  rm -rf "${APP:?}/$name"
  ln -s "$DATA/$name" "$APP/$name"
done
rm -f "$PAUSE" "$PIDFILE"

child=""
stop() {
  [ -n "$child" ] && kill "$child" 2>/dev/null
  rm -f "$PIDFILE"
  exit 0
}
trap stop TERM INT

if [ -z "${HISENSE_HOST:-}" ]; then
  echo "alvidaa: HISENSE_HOST is not set; put the TV's LAN IP in the container environment" >&2
  exit 1
fi

told=""
while :; do
  if [ -f "$PAUSE" ] || [ ! -s "$DATA/keys/tokens.json" ]; then
    if [ -z "$told" ] && [ ! -f "$PAUSE" ]; then
      echo "alvidaa: not paired with the TV yet (no tokens.json in $DATA/keys)."
      echo "alvidaa: open a console in this container and run:  pair"
      echo "alvidaa:   (from the host:  docker exec -it <container> pair)"
      told=1
    fi
    sleep 2 & wait $!
    continue
  fi
  told=""
  echo "alvidaa: starting server for TV $HISENSE_HOST on port $PORT"
  python "$APP/vidaa_server.py" "$HISENSE_HOST" "$PORT" &
  child=$!
  echo "$child" > "$PIDFILE"
  wait "$child"
  code=$?
  child=""
  rm -f "$PIDFILE"
  [ -f "$PAUSE" ] || echo "alvidaa: server exited (code $code); restarting in 3s"
  sleep 3 & wait $!
done
