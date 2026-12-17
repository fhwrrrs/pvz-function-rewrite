#!/bin/sh
# No network access, installation, extraction or save migration.
set -eu
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd -P)
cd -- "${1:-$here}"
if [ ! -r main.pak ]; then
    printf '%s\n' 'Missing main.pak. Put your original main.pak and properties/ together in the game data directory.' >&2
    exit 1
fi
if [ ! -r properties/partner_logo.jpg ] && [ ! -r properties/partner_logo.png ]; then
    printf '%s\n' 'Missing properties/partner_logo.jpg. Restore the original properties/ directory beside main.pak.' >&2
    exit 1
fi
exec "$here/pvz-linux"
