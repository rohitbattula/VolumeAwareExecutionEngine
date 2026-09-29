#!/bin/bash

cd "$(dirname "$0")/cmake-build-release" || exit 1

cleanup() {
    kill "${MD_PID:-}" "${OE_PID:-}" 2>/dev/null
}

trap cleanup EXIT INT TERM

./md_client > md_client.log 2>&1 &
MD_PID=$!

./oe_client > oe_client.log 2>&1 &
OE_PID=$!

echo "MD output: cmake-build-release/md_client.log"
echo "OE output: cmake-build-release/oe_client.log"

wait "$MD_PID"
wait "$OE_PID"