#!/bin/ksh
# The marker ties the launcher to its own release. Only an iDrive selection
# can start an operation. Reinserting an old stick never repeats a command.
USB=/fs/usb0
case "$1" in
    /fs/usb[0-9]) USB=$1 ;;
    /fs/usb[0-9]/) USB=${1%/} ;;
esac
BOX="$USB/E91"
[ -f "$BOX/MAINT" ] && [ -f "$BOX/START.TXT" ] || exit 1
IFS= read -r MARK < "$BOX/START.TXT" || exit 1
[ "$MARK" = "@TOKEN@" ] || exit 1
exec >> "$USB/RESULT.TXT" 2>&1 || exit 1
echo "START 1019C 0.6 menu @SHORT@"
umask 077
RAM=/tmp/e91maint.$$
[ ! -e "$RAM" ] || exit 1
if /bin/cp "$BOX/MAINT" "$RAM" &&
   /mnt/EFS_RO/opt/bin/cmp -s "$BOX/MAINT" "$RAM" &&
   /mnt/EFS_RO/opt/bin/chmod 500 "$RAM"; then
    "$RAM" "$USB" menu </dev/null
    RC=$?
else
    echo "STOP staging failed"
    RC=1
fi
/usr/bin/rm -f "$RAM"
/bin/sync
exit "$RC"
