#!/system/bin/sh

MODE="${1:-post}"

sync_dir() {
    SRC="$1"
    DST="$2"
    [ -d "$SRC" ] || return 1
    mkdir -p "$DST"
    chown root:radio "$DST"
    chmod 0770 "$DST"
    COPIED=0
    for f in "$SRC"/*; do
        [ -f "$f" ] || continue
        base="${f##*/}"
        if [ ! -s "$DST/$base" ]; then
            cp "$f" "$DST/$base"
            chown root:radio "$DST/$base"
            chmod 0660 "$DST/$base"
            COPIED=1
        fi
    done
    return 0
}

set_bt_addr() {
    if [ -r /efs/bluetooth/bt_addr ]; then
        BT_ADDR="$(tr -d '\r\n ' < /efs/bluetooth/bt_addr)"
        case "$BT_ADDR" in
            [0-9A-Fa-f][0-9A-Fa-f]:[0-9A-Fa-f][0-9A-Fa-f]:[0-9A-Fa-f][0-9A-Fa-f]:[0-9A-Fa-f][0-9A-Fa-f]:[0-9A-Fa-f][0-9A-Fa-f]:[0-9A-Fa-f][0-9A-Fa-f])
                setprop persist.service.bdroid.bdaddr "$BT_ADDR"
                ;;
        esac
    fi
}

mkdir -p /data/nvram/md/NVRAM/NVD_IMEI /data/nvram/md/NVRAM/CALIBRAT
chown root:system /data/nvram
chmod 0771 /data/nvram
chown root:radio /data/nvram/md /data/nvram/md/NVRAM /data/nvram/md/NVRAM/NVD_IMEI /data/nvram/md/NVRAM/CALIBRAT
chmod 0770 /data/nvram/md /data/nvram/md/NVRAM /data/nvram/md/NVRAM/NVD_IMEI /data/nvram/md/NVRAM/CALIBRAT

sync_dir /nvdata/md/NVRAM/NVD_IMEI /data/nvram/md/NVRAM/NVD_IMEI
sync_dir /nvdata/md/NVRAM/CALIBRAT /data/nvram/md/NVRAM/CALIBRAT
set_bt_addr

if [ "$MODE" = "post" ]; then
    if [ -e /dev/ccci_aud ]; then
        chown media:audio /dev/ccci_aud
        chmod 0666 /dev/ccci_aud
    fi
fi

exit 0
