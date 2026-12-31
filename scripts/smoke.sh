#!/usr/bin/env bash
# End-to-end check of the web back end. Uses a temporary data directory, never ./data.
# Usage: bash scripts/smoke.sh [port]
cd "$(dirname "$0")/.." || exit 1
PORT=${1:-18088}; BASE="http://127.0.0.1:$PORT"; TMP=$(mktemp -d); BAD=0
./build/smart_teaching --serve --port "$PORT" --data "$TMP" > "$TMP/server.log" 2>&1 &
PID=$!
trap 'kill $PID 2>/dev/null; wait $PID 2>/dev/null; rm -rf "$TMP"' EXIT
for _ in $(seq 50); do curl -s -o /dev/null "$BASE/api/me" && break; sleep 0.1; done
kill -0 $PID 2>/dev/null || { cat "$TMP/server.log"; echo "smoke: server did not start"; exit 1; }

login() { curl -s "$BASE/api/login" -d "{\"role\":\"$1\",\"id\":\"$2\",\"password\":\"123456\"}" | sed -n 's/.*"token":"\([0-9a-f]*\)".*/\1/p'; }
check() {   # check <expected code> <token> <path> [extra curl args]
    local want=$1 token=$2 path=$3; shift 3
    local got; got=$(curl -s -o /dev/null -w '%{http_code}' -H "Authorization: Bearer $token" "$@" "$BASE$path")
    if [ "$got" = "$want" ]; then echo "ok   $got $path"; else echo "FAIL $path: expected $want, got $got"; BAD=1; fi
}
A=$(login admin admin); T=$(login teacher T007); S=$(login student 25120008)
check 401 "" /api/me
check 200 "$A" /api/overview
check 200 "$T" "/api/grading?course=2"
check 403 "$T" "/api/grading?course=0"
check 200 "$S" /api/scores/mine
check 403 "$S" /api/overview
check 404 "$S" /favicon.ico
# A body far larger than one socket read, then one over the 1 MiB limit; the server must survive both.
{ printf '{"course":2,"text":"'; head -c 100000 /dev/zero | tr '\0' 'a'; printf '"}'; } > "$TMP/big.json"
{ printf '{"course":2,"text":"'; head -c 2000000 /dev/zero | tr '\0' 'a'; printf '"}'; } > "$TMP/huge.json"
check 200 "$S" /api/questions --data-binary "@$TMP/big.json"
check 400 "$S" /api/questions --data-binary "@$TMP/huge.json"
check 200 "$S" /api/questions/mine
# An idle connection (browsers open spare ones) must not block other requests.
exec 3<>"/dev/tcp/127.0.0.1/$PORT"
check 200 "$S" /api/me --max-time 3
exec 3>&-
[ $BAD = 0 ] && echo "smoke: all checks passed"
exit $BAD
