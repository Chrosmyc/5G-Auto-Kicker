#!/usr/bin/env zsh


# Wird später gestartet
SCRIPT_NAME="launch_interface.zsh"

source /home/nvidia/5G-Auto-Kicker/install/setup.zsh

pkill -f auto_kicker
fuser -k 9090/tcp > /dev/null 2>&1 
fuser -k 8080/tcp > /dev/null 2>&1 
fuser -k 8000/tcp > /dev/null 2>&1 

# Wir holen uns den absoluten Pfad basierend auf unserem aktuellen Verzeichnis
SCRIPT_DIR="$(cd "$(dirname "${(%):-%N}")" >/dev/null 2>&1 && pwd)"

# Pfade zu Projekt-Ordnern
SRC_DIR="$SCRIPT_DIR/src"
BUILD_DIR="$SCRIPT_DIR/build"
INSTALL_MARKER="$SCRIPT_DIR/install/setup.zsh"
# -----------------------

# Prüfen, ob Interface bereits läuft
if pgrep -f "$SCRIPT_NAME" >/dev/null; then
  echo "[INFO] '$SCRIPT_NAME' läuft bereits."
  echo "Abbruch"
  sleep 3
  exit 0
fi

# Prüfen, ob seit dem letzten Build etwas in src/ geändert wurde
# Wir vergleichen Zeitstempel von src/ gegen das install-Setup-Skript
if [ -e "$INSTALL_MARKER" ]; then
  # find liefert eine Zeile aus, wenn eine Datei in src neuer als install/setup.zsh ist
  if find "$SRC_DIR" -type f -newer "$INSTALL_MARKER" | grep -q .; then
    echo "[INFO] Änderungen in src/ seit letztem Build erkannt!"
    echo "       Falls nötig: 'colcon build' ausführen"
    sleep 5
  else
    echo "[INFO] Kein neuer Build notwendig."
    sleep 2
  fi
else
  echo "[WARNUNG] '$INSTALL_MARKER' nicht gefunden – Build-Status unbekannt."
  sleep 4
fi

if [[ "$1" == "DEBUG" ]]; then
  gnome-terminal -- zsh -c "export TERMINAL_TAG=auto_kicker; ros2 launch rosbridge_server rosbridge_websocket_launch.xml; exec zsh"
  gnome-terminal -- zsh -c "export TERMINAL_TAG=auto_kicker; ros2 run main_interface web_node --ros-args -p debug_mode:=true; exec zsh"
  sleep 4
  gnome-terminal -- zsh -c "export TERMINAL_TAG=auto_kicker; firefox http://localhost:8000/"
else
  nohup env TERMINAL_TAG=auto_kicker ros2 launch rosbridge_server rosbridge_websocket_launch.xml > /dev/null 2>&1 &
  nohup env TERMINAL_TAG=auto_kicker ros2 run main_interface web_node --ros-args -p debug_mode:=false > /dev/null 2>&1 &
  sleep 4
  nohup env TERMINAL_TAG=auto_kicker firefox http://localhost:8000/ >  /dev/null 2>&1 &
  sleep 2
fi




