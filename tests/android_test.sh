#!/bin/bash
# android_test.sh ROOT_TOOL DIR: root in an Android that is not One UI. All fake.
tool=$1 dir=$2
here=$(cd "$(dirname "$0")" && pwd)
rm -rf "$dir"; mkdir -p "$dir"; cd "$dir" || exit 1
export PATH=$here/fake:$PATH SETTING=$dir/setting DATA=$dir
failures=0
check() { if [ "$1" = 0 ]; then echo "ok   $2"; else echo "FAIL $2"; failures=1; fi; }
says() { [ "${got%% *}" = "$1" ]; check $? "$2: $got"; }
member() { python3 -c 'import json, sys; print(json.load(open(sys.argv[1])).get("android.theme.customization." + sys.argv[2]))' "$SETTING" "$1"; }
color() { sed -n "s/^system_$1=//p" "$SETTING.colors"; }
original='{"android.theme.customization.color_source":"home_wallpaper"}'
printf '%s\n' "$original" > "$SETTING"

got=$("$tool" check); says status_ready "ready"
got=$("$tool" restore); says error_no_backup "restore without backup"

got=$("$tool" custom); says status_applied "color by color"
[ "$(cat "$SETTING.overlay_call")" = "uid=0 /data/app/dev.trindade.syscolors/base.apk /system/bin dev.trindade.syscolors.ColorOverlay com.android.shell SystemColors" ]
check $? "calls ColorOverlay as root"
awk 'BEGIN{for(i=0;i<65;i++)printf "%08x\n",4278190080+i*239557}' | cmp - <(head -65 "$SETTING.colors" | sed 's/.*=//')
check $? "the 65 colors go out exactly as chosen"
[ "$(head -65 "$SETTING.colors" | sed 's/=.*//' | sed -n '1p;8p;14p;65p' | tr '\n' ' ')" = "system_accent1_0 system_accent1_500 system_accent2_0 system_neutral2_1000 " ]
check $? "with the right names"
[ "$(color primary_light) $(color primary_dark) $(color primary_fixed)" = "$(color accent1_600) $(color accent1_200) $(color accent1_100)" ]
check $? "Android 14's names follow them"
[ -z "$(sed 's/=.*//' "$SETTING.colors" | sort | uniq -d)" ] && ! grep -vqE '^system_[a-z0-9_]+=ff[0-9a-f]{6}$' "$SETTING.colors"
check $? "no repeated or strange colors"
[ "$(member theme_style)" = TONAL_SPOT ]; check $? "the setting gets a style that Android has"

got=$("$tool" style:VIBRANT:12ab9f); says status_applied "a style"
[ "$(member system_palette) $(member theme_style)" = "12AB9F VIBRANT" ]; check $? "color and style in the setting"
light=$((16#$(color neutral1_50 | cut -c3-4))) dim=$((16#$(color neutral1_100 | cut -c3-4))) between=$((16#$(color surface_container_light | cut -c3-4)))
[ $between -le $light ] && [ $between -ge $dim ]; check $? "tones that are not in the palette are between the others"

boot=$dir/service.d/system_colors.sh
start() { rm -f "$SETTING.colors"; PATH=$dir/fast:$PATH sh "$boot"; }
mkdir fast; printf "#!/bin/sh\n" > fast/sleep; chmod +x fast/sleep
cp "$SETTING.colors" expected; touch busy; FAKE_BUSY=$dir/busy start; [ ! -e busy ] && cmp expected "$SETTING.colors" && [ -x "$boot" ]
check $? "the same colors after a restart"
cp "$boot" copy; cp "$SETTING" setting_copy
FAKE_UNINSTALLED=1 start; [ ! -e "$SETTING.colors" ] && [ ! -e "$boot" ]; check $? "not without the app"
cp copy "$boot"; echo '{"_applied_timestamp":5}' > "$SETTING"; start
[ ! -e "$SETTING.colors" ]; check $? "nor if something else changed the color"
cp copy "$boot"; cp setting_copy "$SETTING"

got=$(FAKE_SHIZUKU=ok "$tool" use:shizuku style:VIBRANT:0000ff | tail -1); says status_applied_shizuku "then Shizuku"
[ ! -e "$SETTING.colors" ]; check $? "root's colors do not hide Shizuku's"
"$tool" custom > /dev/null
got=$("$tool" restore); says status_restored "restore"
[ "$(cat "$SETTING")" = "$original" ] && [ ! -e "$SETTING.colors" ] && [ ! -e material_backup.txt ] && [ ! -e "$boot" ]
check $? "everything is back"
got=$(FAKE_NO_OVERLAY=1 "$tool" custom); says error_overlay "Android refuses"
got=$("$tool" restore); says status_restored "which can be undone"
exit $failures
