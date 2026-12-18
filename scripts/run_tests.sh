#!/usr/bin/env bash
# Builds and runs the chat integration test suite against the real server.
set -euo pipefail
cd "$(dirname "$0")/.."  # repo root (script lives in scripts/)

SERVER=./build/chat_server
TEST=./build/chat_test
PORT=52080

if [ ! -x "$SERVER" ] || [ ! -x "$TEST" ]; then
    echo "build artifacts missing - run: cmake -S . -B build && cmake --build build" >&2
    exit 1
fi

"$SERVER" $PORT >server.log 2>&1 &
SERVER_PID=$!
trap 'kill $SERVER_PID 2>/dev/null || true' EXIT
sleep 0.5

"$TEST" $PORT
