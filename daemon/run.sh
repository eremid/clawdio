#!/bin/bash
# Lance l'application Clawdio (daemon + icône dans la barre des menus) sur macOS.
#
#   daemon/run.sh            démarre en arrière-plan (le terminal peut être fermé)
#   daemon/run.sh --fg       démarre au premier plan, logs dans le terminal
#   daemon/run.sh stop       arrête l'application
#   daemon/run.sh restart    redémarre (après une mise à jour du code)
#   daemon/run.sh status     dit si elle tourne
#   daemon/run.sh logs       suit le journal
#
# Au premier lancement, crée l'environnement Python (daemon/.venv) et installe
# les dépendances ; les réinstalle quand requirements.txt change.

set -euo pipefail

DAEMON_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_DIR="$(dirname "$DAEMON_DIR")"
VENV="$DAEMON_DIR/.venv"
PY="$VENV/bin/python"
APP="$DAEMON_DIR/gui/app_gui.py"
REQS="$DAEMON_DIR/requirements.txt"
STAMP="$VENV/.requirements-installed"
LOG="$HOME/Library/Logs/clawdio.log"

pids() { pgrep -f "$APP" || true; }

ensure_venv() {
    if [ ! -x "$PY" ]; then
        echo "Création de l'environnement Python…"
        if command -v uv >/dev/null 2>&1; then
            uv venv --quiet --python 3.12 "$VENV"
        else
            python3 -m venv "$VENV"
        fi
    fi
    if [ ! -f "$STAMP" ] || [ "$REQS" -nt "$STAMP" ]; then
        echo "Installation des dépendances…"
        if command -v uv >/dev/null 2>&1; then
            uv pip install --quiet --python "$PY" -r "$REQS"
        else
            "$PY" -m pip install --quiet -r "$REQS"
        fi
        touch "$STAMP"
    fi
}

start() {
    if [ -n "$(pids)" ]; then
        echo "Clawdio tourne déjà (PID $(pids | tr '\n' ' '))."
        return 0
    fi
    ensure_venv
    cd "$REPO_DIR"
    if [ "${1:-}" = "--fg" ]; then
        exec "$PY" "$APP"
    fi
    mkdir -p "$(dirname "$LOG")"
    nohup "$PY" "$APP" >>"$LOG" 2>&1 </dev/null &
    disown
    sleep 2
    if [ -n "$(pids)" ]; then
        echo "Clawdio démarré (PID $(pids | tr '\n' ' ')). Journal : $LOG"
    else
        echo "Clawdio s'est arrêté au démarrage. Fin du journal :" >&2
        tail -n 20 "$LOG" >&2
        exit 1
    fi
}

stop() {
    local p
    p="$(pids)"
    if [ -z "$p" ]; then
        echo "Clawdio ne tourne pas."
        return 0
    fi
    kill $p
    for _ in 1 2 3 4 5; do
        [ -z "$(pids)" ] && { echo "Clawdio arrêté."; return 0; }
        sleep 1
    done
    echo "Arrêt forcé."
    kill -9 $(pids) 2>/dev/null || true
}

case "${1:-start}" in
    start|--fg) start "${1:-}" ;;
    stop)       stop ;;
    restart)    stop; start ;;
    status)
        if [ -n "$(pids)" ]; then echo "Clawdio tourne (PID $(pids | tr '\n' ' '))."
        else echo "Clawdio ne tourne pas."; exit 1; fi ;;
    logs)       touch "$LOG"; exec tail -f "$LOG" ;;
    *)          sed -n '2,9p' "$0" | sed 's/^# \{0,1\}//'; exit 2 ;;
esac
