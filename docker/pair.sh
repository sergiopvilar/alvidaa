#!/bin/sh
# Pair this container with the TV. Run it in the container's console:
#
#   pair              TV shows a 4-digit PIN; type it here
#   pair 1234         submit a PIN without prompting (pair.py's own argument; the TV
#                     shows a new code on each run, so this is for scripted use only)
#   pair --status     say whether the container is paired, without touching the TV
#
# The TV allows one MQTT session per identity, so the server is paused while
# this runs and started again by the entrypoint when it finishes.
set -u

DATA="${ALVIDAA_DATA:-/data}"
KEYS="$DATA/keys"
PAUSE=/tmp/alvidaa-pairing
PIDFILE=/tmp/alvidaa-server.pid

if [ "${1:-}" = "--status" ]; then
  if [ -s "$KEYS/tokens.json" ]; then echo "paired (tokens.json present)"; exit 0; fi
  echo "not paired"; exit 1
fi
case "${1:-}" in
  ""|[0-9][0-9][0-9][0-9]) ;;
  *) echo "usage: pair [4-digit-pin] | pair --status" >&2; exit 64 ;;
esac

fail() { echo "pair: $*" >&2; exit 1; }

[ -n "${HISENSE_HOST:-}" ] || fail "HISENSE_HOST is not set (the TV's LAN IP)"
[ -n "${TV_MAC:-}" ] || fail "TV_MAC is not set (the TV's Wi-Fi MAC, e.g. AA:BB:CC:DD:EE:FF)"
if [ ! -f "$KEYS/vidaa_cert.pem" ] || [ ! -f "$KEYS/vidaa_key.pem" ]; then
  if [ ! -f "$KEYS/rcm_certchain_pem.cer" ] || [ ! -f "$KEYS/rcm_pem_privkey.pkcs8" ]; then
    fail "no client certificate in $KEYS — copy vidaa_cert.pem and vidaa_key.pem into the data volume's keys/ folder first"
  fi
fi

resume() { rm -f "$PAUSE"; }
trap resume EXIT
trap 'exit 130' INT TERM

touch "$PAUSE"
if [ -f "$PIDFILE" ]; then
  pid="$(cat "$PIDFILE")"
  echo "pair: pausing the server while pairing"
  kill "$pid" 2>/dev/null
  n=0
  while kill -0 "$pid" 2>/dev/null && [ "$n" -lt 20 ]; do sleep 0.5; n=$((n + 1)); done
  kill -9 "$pid" 2>/dev/null
fi

# pair.py writes tokens.json only on success, so a failed attempt keeps the old pairing.
python /app/server/pair.py "$HISENSE_HOST" ${1:+"$1"}
code=$?
if [ "$code" -eq 0 ]; then
  echo "pair: done — the server starts in a few seconds (docker logs to follow it)"
else
  echo "pair: pairing did not finish (exit $code); run 'pair' again" >&2
fi
exit "$code"
