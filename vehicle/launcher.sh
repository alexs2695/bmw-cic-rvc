#!/bin/ksh
# E91 only. A matching, unused action marker is mandatory even if the CIC
# has kept this launcher from a previous USB insertion.
USB=/fs/usb0
case "$1" in
    /fs/usb[0-9]) USB=$1 ;;
    /fs/usb[0-9]/) USB=${1%/} ;;
esac
BOX="$USB/E91"
[ -f "$BOX/MAINT" ] && [ ! -e "$BOX/FERTIG.TXT" ] || exit 1
ACTION=
for NAME in INSTALL AKTIV LOG RUECK BACKUP; do
    [ -f "$BOX/$NAME.TXT" ] || continue
    [ -z "$ACTION" ] || exit 1
    case "$NAME" in
        INSTALL) ACTION=install ;;
        AKTIV) ACTION=activate ;;
        LOG) ACTION=logs ;;
        RUECK) ACTION=remove ;;
        BACKUP) ACTION=backup ;;
    esac
    REQUEST="$BOX/$NAME.TXT"
done
[ -n "$ACTION" ] || exit 1
IFS= read -r MARK < "$REQUEST" || exit 1
[ "$MARK" = "@TOKEN@" ] || exit 1
exec >> "$USB/RESULT.TXT" 2>&1 || exit 1
echo "START 1019C 0.6 $ACTION @SHORT@"
umask 077
RAM=/tmp/e91maint.$$
[ ! -e "$RAM" ] || exit 1
if /bin/cp "$BOX/MAINT" "$RAM" &&
   /mnt/EFS_RO/opt/bin/cmp -s "$BOX/MAINT" "$RAM" &&
   /mnt/EFS_RO/opt/bin/chmod 500 "$RAM" &&
   /bin/mv "$REQUEST" "$BOX/FERTIG.TXT"; then
    /bin/sync
    "$RAM" "$USB" "$ACTION"
    RC=$?
else
    echo "STOP staging or disarming failed"
    RC=1
fi
/usr/bin/rm -f "$RAM"
if [ "$RC" = 0 ]; then
    echo "DONE $ACTION"
else
    echo "ERROR $ACTION $RC"
fi
/bin/sync
exit "$RC"
