#!/usr/bin/env bash
# End-to-end check against the real simulator.
#
# Starts the simulator with tests/scenario_lights.json, starts the monitor,
# makes a fixed series of changes through the simulator's API, then compares
# the monitor's stdout with tests/scenario_expected.txt.
#
# Usage (from the LightMonitor folder, in Linux, macOS or Git Bash):
#   tests/scenario.sh <monitor binary> <simulator folder>
# e.g.
#   tests/scenario.sh build/LightMonitor ../LightSimulator
#   tests/scenario.sh x64/Debug/LightMonitor.exe ../LightSimulator    (Git Bash)
#
# Needs curl, and port 8080 free (the monitor's address is fixed).
set -u

HUB="http://localhost:8080"
STEP_WAIT=2  # seconds; two poll intervals, so each change is seen

die() { echo "FAIL: $*" >&2; exit 1; }

[ $# -eq 2 ] || die "usage: $0 <monitor binary> <simulator folder>"
TESTS="$(cd "$(dirname "$0")" && pwd)"
MONITOR="$(cd "$(dirname "$1")" && pwd)/$(basename "$1")"
SIM_DIR="$(cd "$2" && pwd)" || die "no simulator folder at $2"
[ -x "$MONITOR" ] || die "no monitor binary at $1 (build it first)"

case "$(uname -s)" in
    Linux*)  SIM="$SIM_DIR/LightSimulator_linux_amd64" ;;
    Darwin*) SIM="$SIM_DIR/LightSimulator_darwin_amd64" ;;
    *)       SIM="$SIM_DIR/LightSimulator_windows_amd64.exe" ;;
esac
[ -x "$SIM" ] || die "no simulator binary at $SIM"

curl -s -o /dev/null "$HUB/lights" && die "something is already listening on $HUB; stop it first"

WORK="$(mktemp -d)"
SIM_PID=""
MONITOR_PID=""
cleanup() {
    [ -n "$MONITOR_PID" ] && kill "$MONITOR_PID" 2>/dev/null
    [ -n "$SIM_PID" ] && kill "$SIM_PID" 2>/dev/null
    rm -rf "$WORK"
}
trap cleanup EXIT

# The simulator serves its web page from ./public_html, so run it from its folder.
(cd "$SIM_DIR" && exec "$SIM" --data "$TESTS/scenario_lights.json") > "$WORK/simulator.log" 2>&1 &
SIM_PID=$!
for _ in $(seq 1 20); do
    curl -s -o /dev/null "$HUB/lights" && break
    sleep 0.5
done
curl -s -o /dev/null "$HUB/lights" || die "simulator did not start (see its log above)"

"$MONITOR" > "$WORK/stdout.txt" 2> "$WORK/stderr.txt" &
MONITOR_PID=$!
sleep "$STEP_WAIT"

change() {  # method, path, [json body]
    curl -s -o /dev/null -X "$1" "$HUB$2" ${3:+-d "$3"} || die "curl $1 $2 failed"
    sleep "$STEP_WAIT"
}
change PUT    /lights/1 '{"on": false}'                      # prints on: false
change PUT    /lights/2 '{"on": true, "brightness": 191}'    # prints on, then brightness 75
change PUT    /lights/2 '{"brightness": 192}'                # still 75%: prints nothing
change PUT    /lights/1 '{"name": "Renamed Lamp"}'           # renames are not reported
change POST   /lights   '{"id": "3", "name": "Blue Lamp", "room": "Living Room", "on": true, "brightness": 145}'
change DELETE /lights/3                                      # prints the removal sentence

kill "$MONITOR_PID"
wait "$MONITOR_PID" 2>/dev/null
MONITOR_PID=""

# Windows writes CRLF; compare without it.
if ! diff <(tr -d '\r' < "$TESTS/scenario_expected.txt") <(tr -d '\r' < "$WORK/stdout.txt"); then
    die "stdout differs from tests/scenario_expected.txt (diff above: < expected, > actual)"
fi
if [ -s "$WORK/stderr.txt" ]; then
    cat "$WORK/stderr.txt" >&2
    die "the monitor wrote to stderr"
fi
echo "PASS: scenario output matches tests/scenario_expected.txt"
