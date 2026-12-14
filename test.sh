#!/usr/bin/env bash
# Run with bash test.sh after building BusyBox on Linux.
set -eu
export LC_ALL=C
cd "$(dirname "$0")"
bb=$PWD/busybox
fail() { echo "FAIL: $*" >&2; exit 1; }
[ -x "$bb" ] || fail "Build ./busybox first"
applets=$("$bb" --list)
for name in inotifyd dirsnap; do
    grep -Fxq "$name" <<< "$applets" || fail "Enable $name and rebuild BusyBox"
done

work=$(mktemp -d)
pid=
cleanup() {
    if [ -n "$pid" ]; then
        kill "$pid" 2>/dev/null || :
        wait "$pid" 2>/dev/null || :
    fi
    rm -rf -- "$work"
}
trap cleanup EXIT
trap 'exit 130' INT TERM
cd "$work"
mkdir -p demo/sub
echo Hello > demo/sub/test.txt
echo Delete > demo/delete.txt
"$bb" dirsnap -s snapshot.txt demo
"$bb" dirsnap -d snapshot.txt demo > before
[ ! -s before ] || fail "Unexpected changes immediately after snapshot"

"$bb" inotifyd -r -l event.log - demo:ncdwD > /dev/null &
pid=$!
# Wait for both initial directories to be registered before changing files.
ready() {
    awk '/^inotify wd:/ {n++} END {exit (n < 2)}' /proc/"$pid"/fdinfo/* 2>/dev/null
}
logged() {
    awk -F '\t' -v event="$1" -v path="$2" '
        $1 ~ /^[0-9-]+ [0-9:]+$/ && $2 == event && $3 == path {found=1}
        END {exit !found}' event.log
}
await() {
    local i
    for ((i=0; i<100; i++)); do
        kill -0 "$pid" 2>/dev/null || fail "inotifyd stopped"
        if "$@"; then return 0; fi
        sleep 0.05
    done
    cat event.log >&2 || :
    fail "Timed out waiting for $*"
}
await ready
echo New > demo/new.txt
echo Modified >> demo/sub/test.txt
rm demo/delete.txt
mkdir demo/newfolder
await logged n demo/newfolder
echo Recursive > demo/newfolder/inside.txt
await logged n demo/new.txt
await logged c demo/sub/test.txt
await logged d demo/delete.txt
await logged n demo/newfolder/inside.txt
echo 'PASS: recursive monitoring and timestamped event log'

"$bb" dirsnap -d snapshot.txt demo > changes
printf '%s\n' '+ demo/new.txt' '+ demo/newfolder/inside.txt' \
    '~ demo/sub/test.txt' '- demo/delete.txt' | sort > expected
sort changes > actual
diff -u expected actual || fail "Snapshot mismatch"
cat actual
echo 'PASS: snapshot save and comparison'

rm demo/newfolder/inside.txt
rmdir demo/newfolder
await logged D demo/newfolder
await logged x demo/newfolder
echo 'PASS: directory deletion and watch removal'
