#!/usr/bin/env bash
# The TamerOnline dedicated server on Linux (docs/pipeline/server-linux.md). Run from the unpacked LinuxServer folder:
#   ./start-server.sh <public ip> [map] [port]
# It registers itself in the backend at <public ip>:<port>, so the game's Play finds it. Ctrl+C stops it.
set -euo pipefail
HOST="${1:?usage: ./start-server.sh <public ip> [map] [port]}"
MAP="${2:-/Game/TamerOnline/Maps/L_Starter}"
PORT="${3:-7777}"
cd "$(dirname "$0")"
chmod +x ./TamerOnlineServer.sh
exec ./TamerOnlineServer.sh "$MAP" -port="$PORT" -log \
  "-ini:Game:[/Script/PTOnline.PTOnlineSettings]:DevServerHost=$HOST"
