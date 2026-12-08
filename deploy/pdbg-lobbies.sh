#!/bin/sh
# pdbg-lobbies.sh - runs Pub Dick's BG lobbies (pubdicksbg-server, 25 a match: people, then bots) on a Linux machine
# with systemd: N lobbies, lobby 1 on UDP 27019, lobby 2 on 27020, and so on. Each is a service that starts with the
# machine and comes back if it stops (deploy/pubdicksbg-lobby@.service), as its own unprivileged user (pdbg), sandboxed.
# It lives beside Fog City Fury's lobbies (fcf-lobbies.sh, /opt/fogcityfury, 27015 up) and touches nothing of theirs:
# four of each fit the eight ports 27015-27022.
#
#   sudo ./pdbg-lobbies.sh install [N] [SERVER]  set up and start N lobbies (default 4); SERVER: the pubdicksbg-server
#                                                binary (default: ./pubdicksbg-server, then ../pubdicksbg-server); one
#                                                for this machine: PubDicksBG-Server-Linux-x64, -arm64 or -armhf
#   sudo ./pdbg-lobbies.sh update SERVER         a new server binary into every lobby, then restart them
#   sudo ./pdbg-lobbies.sh start|stop|restart    every lobby
#   ./pdbg-lobbies.sh status                     each lobby: running or not, its port, joins lately
#   ./pdbg-lobbies.sh logs N                     lobby N's log, following (Ctrl+C to stop)
#   sudo ./pdbg-lobbies.sh remove                stop and take the lobbies off (keeps /opt/pubdicksbg)
#
# Settings (environment, for install): PDBG_NAME (default THADAV.COM BG: lobbies are named "THADAV.COM BG 1" ...),
# PDBG_BASEPORT (27019), PDBG_EXTRA (more server flags for every lobby, e.g. "--lobby 60 --min 2"; see
# pubdicksbg-server --help). The ports must reach this machine (UDP, forwarded on the router); the script opens them
# in ufw or firewalld when either is running.
set -e
DIR=/opt/pubdicksbg
UNIT=pubdicksbg-lobby@.service
NAME=${PDBG_NAME:-THADAV.COM BG}
BASE=${PDBG_BASEPORT:-27019}
EXTRA=${PDBG_EXTRA:-}
HERE=$(cd "$(dirname "$0")" && pwd)

lobbies() { ls "$DIR" 2>/dev/null | sed -n 's/^lobby\([0-9][0-9]*\)\.env$/\1/p' | sort -n; }
need_root() { [ "$(id -u)" = 0 ] || { echo "run it with sudo: sudo $0 $*"; exit 1; }; }
need_systemd() { command -v systemctl >/dev/null 2>&1 || { echo "this needs systemd (systemctl); most Linux systems have it"; exit 1; }; }
find_server() {
    for s in "$1" ./pubdicksbg-server "$HERE/pubdicksbg-server" "$HERE/../pubdicksbg-server"; do
        [ -n "$s" ] && [ -f "$s" ] && { echo "$s"; return; }
    done
    echo "no pubdicksbg-server found: give its path (from the release, or 'make pubdicksbg-server')" >&2; exit 1
}
ports_open() {   # $1 first port, $2 last
    if command -v ufw >/dev/null 2>&1 && ufw status 2>/dev/null | grep -q "Status: active"; then ufw allow "$1:$2/udp" >/dev/null && echo "ufw: UDP $1-$2 open"
    elif command -v firewall-cmd >/dev/null 2>&1 && firewall-cmd --state >/dev/null 2>&1; then
        firewall-cmd --permanent --add-port="$1-$2/udp" >/dev/null && firewall-cmd --reload >/dev/null && echo "firewalld: UDP $1-$2 open"
    else echo "no firewall running here to open; make sure UDP $1-$2 reaches this machine (router port forwarding)"; fi
}

cmd=${1:-help}; [ $# -gt 0 ] && shift
case "$cmd" in
install)
    need_root "$cmd"; need_systemd
    N=${1:-4}; case "$N" in ''|*[!0-9]*) echo "N: a number of lobbies"; exit 1;; esac
    [ "$N" -ge 1 ] && [ "$N" -le 32 ] || { echo "N: 1 to 32"; exit 1; }
    SRV=$(find_server "$2")
    "$SRV" --help >/dev/null 2>&1 || { echo "$SRV does not run on this machine: take the one built for it (x64, arm64 or armhf)"; exit 1; }
    id pdbg >/dev/null 2>&1 || useradd --system --home "$DIR" --shell /usr/sbin/nologin pdbg
    mkdir -p "$DIR"
    install -m 755 "$SRV" "$DIR/pubdicksbg-server"
    [ -f "$HERE/$UNIT" ] || { echo "$UNIT is not beside this script"; exit 1; }
    install -m 644 "$HERE/$UNIT" "/etc/systemd/system/$UNIT"
    for i in $(lobbies); do [ "$i" -gt "$N" ] && { systemctl disable --now "pubdicksbg-lobby@$i" 2>/dev/null || true; rm -f "$DIR/lobby$i.env"; echo "lobby $i off"; }; done
    i=1
    while [ "$i" -le "$N" ]; do
        mkdir -p "$DIR/lobby$i"
        printf 'PORT=%s\nNAME="%s %s"\nEXTRA=%s\n' "$((BASE + i - 1))" "$NAME" "$i" "$EXTRA" > "$DIR/lobby$i.env"
        i=$((i + 1))
    done
    chown -R pdbg:pdbg "$DIR"
    systemctl daemon-reload
    for i in $(lobbies); do systemctl enable "pubdicksbg-lobby@$i" >/dev/null 2>&1; systemctl restart "pubdicksbg-lobby@$i"; done
    ports_open "$BASE" "$((BASE + N - 1))"
    sleep 2; "$0" status
    ;;
update)
    need_root "$cmd"; need_systemd; SRV=$(find_server "$1")
    "$SRV" --help >/dev/null 2>&1 || { echo "$SRV does not run on this machine: take the one built for it (x64, arm64 or armhf)"; exit 1; }
    install -m 755 "$SRV" "$DIR/pubdicksbg-server" && chown pdbg:pdbg "$DIR/pubdicksbg-server"
    for i in $(lobbies); do systemctl restart "pubdicksbg-lobby@$i"; done; echo "every lobby restarted on the new server"
    ;;
start|stop|restart)
    need_root "$cmd"; need_systemd
    for i in $(lobbies); do systemctl "$cmd" "pubdicksbg-lobby@$i"; done; [ "$cmd" = stop ] || { sleep 2; "$0" status; }
    ;;
status)
    need_systemd; [ -n "$(lobbies)" ] || { echo "no lobbies set up (sudo $0 install)"; exit 0; }
    for i in $(lobbies); do
        p=$(sed -n 's/^PORT=//p' "$DIR/lobby$i.env"); s=$(systemctl is-active "pubdicksbg-lobby@$i" 2>/dev/null || true)
        j=$(journalctl -u "pubdicksbg-lobby@$i" --since "-60min" --no-pager -q 2>/dev/null | grep -c " joined" || true)
        printf 'lobby %-2s  UDP %-5s  %-8s  %s joins in the last hour\n' "$i" "$p" "$s" "$j"
    done
    ;;
logs)
    need_systemd; journalctl -u "pubdicksbg-lobby@${1:-1}" -f
    ;;
remove)
    need_root "$cmd"; need_systemd
    for i in $(lobbies); do systemctl disable --now "pubdicksbg-lobby@$i" 2>/dev/null || true; rm -f "$DIR/lobby$i.env"; done
    rm -f "/etc/systemd/system/$UNIT"; systemctl daemon-reload; echo "lobbies removed ($DIR kept)"
    ;;
*)
    sed -n '2,20p' "$0" | sed 's/^# \{0,1\}//'
    ;;
esac
