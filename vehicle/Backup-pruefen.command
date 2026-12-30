#!/bin/zsh -f
set -eu
cd -- "${0:A:h}"
folder=${1:-}
if [[ -z "$folder" ]]; then
    folder=$(/usr/bin/osascript -e 'POSIX path of (choose folder with prompt "Sicherungsordner auswählen, z. B. SAVE/B0001")')
fi
exec /usr/bin/python3 -I check_backup.py "$folder"
