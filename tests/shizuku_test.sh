#!/bin/bash
# shizuku_test.sh ROOT_TOOL DIR: what the app does without root. All fake.
tool=$1 dir=$2
here=$(cd "$(dirname "$0")" && pwd)
rm -rf "$dir"; mkdir -p "$dir"; cd "$dir" || exit 1
export PATH=$here/fake:$PATH SETTING=$dir/setting DATA=$dir FAKE_NO_ROOT=1 FAKE_SHIZUKU=ok
backup=$dir/material_backup.txt
failures=0
check() { if [ "$1" = 0 ]; then echo "ok   $2"; else echo "FAIL $2"; failures=1; fi; }
says() { [ "${got%% *}" = "$1" ]; check $? "$2: $got"; }
member() { python3 -c 'import json, sys; print(json.load(open(sys.argv[1])).get(sys.argv[2]))' "$SETTING" "$1"; }
theme=android.theme.customization
original='{"_applied_timestamp":1,"'$theme'.system_palette":"000000","it'"'"'s":{"a":["}",2]},"'$theme'.color_both":"0"}'

got=$(env -u FAKE_SHIZUKU "$tool" check); says error_no_access "no root and no Shizuku"
got=$(FAKE_SHIZUKU=denied "$tool" check); says error_shizuku_denied "denied"
got=$("$tool" check); says status_ready_shizuku "allowed"
got=$("$tool" restore); says error_no_backup "restore without backup"

got=$("$tool" is_one_ui); says no "another Android"
got=$(FAKE_ONE_UI=80500 "$tool" is_one_ui); says yes "One UI, found with Shizuku"
got=$(FAKE_ONE_UI=80500 env -u FAKE_NO_ROOT "$tool" is_one_ui); says yes "One UI, found with root"

# choosing one of them
got=$("$tool" use:root check); says error_root_denied "only root"
got=$(env -u FAKE_SHIZUKU "$tool" use:shizuku check); says error_shizuku_not_running "only Shizuku"
got=$("$tool" use:root check use:shizuku check | tail -1); says status_ready_shizuku "from root to Shizuku"
got=$(env -u FAKE_NO_ROOT "$tool" use:shizuku check); says status_ready_shizuku "Shizuku even with root"
got=$(env -u FAKE_NO_ROOT FAKE_SHIZUKU=denied "$tool" use:shizuku check); says error_shizuku_denied "no fallback to root"

# another Android: no Samsung overlay
printf '%s\n' "$original" > "$SETTING"
got=$("$tool" style:VIBRANT:12ab9f | tail -1); says status_applied_shizuku "apply"
[ "$(member $theme.system_palette) $(member $theme.theme_style) $(member $theme.color_source) $(member $theme.color_both)" = "12AB9F VIBRANT preset 0" ]
check $? "the setting has the color and the style"
[ "$(member "it's")" = "{'a': ['}', 2]}" ]; check $? "other members are kept"
[ "$(member $theme.accent_color)" = None ]; check $? "no accent_color in Android 14"
got=$(FAKE_SDK=31 "$tool" style:TONAL_SPOT:FF0000 | tail -1); [ "$(member $theme.accent_color)" = FF0000 ]
check $? "accent_color in Android 12"
got=$("$tool" restore); says status_restored "restore"
[ "$(cat "$SETTING")" = "$original" ] && [ ! -e "$backup" ]; check $? "the original setting is back, unchanged"

# One UI, and the setting did not exist
rm -f "$SETTING"
for state in x " "; do
        echo "$state" > "$SETTING.overlay"
        got=$("$tool" style:RAINBOW:0000FF | tail -1); says status_applied_shizuku "One UI [$state]"
        sleep 1.5
        [ "$(member $theme.system_palette)" = 0000FF ] && [ "$(cat "$SETTING.overlay")" = x ]
        check $? "the color stays after One UI erases it"
        got=$("$tool" restore); says status_restored "restore [$state]"
        sleep 1.5
        [ ! -e "$SETTING" ] && [ "$(cat "$SETTING.overlay")" = "$state" ]; check $? "back to [$state], without a setting"
done
rm "$SETTING.overlay"

printf '%s\n' "$original" > "$SETTING"
for s in CLASSIC FIDELITY CONTENT CMF; do
        got=$("$tool" style:$s:FF0000 | tail -1); says error_style_needs_root "$s"
done
got=$(FAKE_SDK=33 "$tool" style:MONOCHROMATIC:FF0000 | tail -1); says error_style_needs_root "Monochrome in Android 13"
got=$(FAKE_NO_SETTINGS=1 "$tool" style:VIBRANT:FF0000 | tail -1); says error_setting "settings refuses"
[ "$(cat "$SETTING")" = "$original" ] && [ ! -e "$backup" ]; check $? "on errors nothing changes"
exit $failures
