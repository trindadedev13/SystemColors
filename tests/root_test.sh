#!/bin/bash
# root_test.sh PALETTE_TOOL ROOT_TOOL DIR
# Compares the app with the original oneui_colors.sh. su, id and service are fake.
palette_tool=$1 root_tool=$2 dir=$3
here=$(cd "$(dirname "$0")" && pwd)
rm -rf "$dir"; mkdir -p "$dir"; cd "$dir" || exit 1
export FAKE_ONE_UI=60101 LAST=$dir/last.txt BKP=$dir/backup.txt
failures=0
check() { if [ "$1" = 0 ]; then echo "ok   $2"; else echo "FAIL $2"; failures=1; fi; }

# a palette file like One UI's; made once, because mawk's rand() changes every time
awk 'BEGIN{srand(7); split("255 252 240 225 198 171 145 119 94 71 48 28 0",t," ")
  for(k=0;k<2;k++)for(l=0;l<5;l++)for(i=1;i<=13;i++){r=t[i];g=t[i];b=t[i]
    if(r>0&&r<255){r=int(r*(0.8+rand()*0.2));b=int(b*(0.8+rand()*0.2))}
    printf "%d\n",r*65536+g*256+b-16777216}
  print 0; print "@TONAL_SPOT"}' > original.txt
reset() { cp original.txt "$LAST"; rm -f "$BKP" "$LAST.calls"; }

# 1. same palette as the script, for many seeds
sed -n '/^gerar() {/,/^}/p' "$here/oneui_colors.sh" > gerar.sh; . ./gerar.sh
seeds="FF4081 000000 FFFFFF 808080 FF0000 00FF00 0000FF FFFF00 00FFFF FF00FF 010203 FEFEFE
  $(awk 'BEGIN{srand(3);for(i=0;i<200;i++)printf "%06X ",int(rand()*16777216)}')"
for s in $seeds; do sed -n 1,65p original.txt | sed 's/$/,/' | gerar "$s" aplicar | grep -oE -- '-?[0-9]+'; done > script.palettes
"$palette_tool" $seeds < original.txt > app.palettes
[ "$(wc -l < script.palettes)" = $((65 * $(echo $seeds | wc -w))) ] && cmp script.palettes app.palettes
check $? "same palette as the script for $(echo $seeds | wc -w) seeds"

# 2. same calls to the service and same files
export PATH=$here/fake:$PATH
run_all() { # script or app
  reset
  for a in "2196F3" "FF4081" ""; do
    if [ $1 = app ]; then "$root_tool" $([ -n "$a" ] && echo apply:$a || echo restore)
    else sh "$here/oneui_colors.sh" ${a:+aplicar} ${a:-restaurar}; fi > out.txt || { cat out.txt; return 1; }
    { echo "== $a"; cat "$LAST"; echo "-- backup"; cat "$BKP" 2>/dev/null; } >> $1.files
  done
  mv "$LAST.calls" $1.calls
}
run_all script; check $? "the script runs with the fakes"
run_all app; check $? "the app applies twice and restores"
[ "$(wc -l < app.calls)" = 3 ] && cmp script.calls app.calls; check $? "same service calls as the script"
cmp script.files app.files; check $? "same palette and backup files as the script"

# 3. a palette made color by color goes out exactly as chosen
reset
"$root_tool" custom > /dev/null &&
  awk 'BEGIN{for(i=0;i<65;i++)print i*239557-16777216}' | cmp - <(head -65 "$LAST") && cmp original.txt "$BKP"
check $? "65 custom colors"

"$root_tool" gray:808080 > /dev/null && [ "$(sed -n 131p "$LAST")" = 1 ]
check $? "a palette without color is marked as gray"

# 4. on errors nothing changes
expect() { # expected message, description, command...
  local want=$1 what=$2 before got status; shift 2
  rm -f "$LAST.calls"; before=$(cat "$LAST" 2>/dev/null)
  got=$("$@"); status=$?
  [ $status = 1 ] && [ "${got%% *}" = "$want" ] && [ ! -e "$LAST.calls" ] && [ "$before" = "$(cat "$LAST" 2>/dev/null)" ]
  check $? "$what: $got"
}
reset
expect error_no_access "no root" env FAKE_NO_ROOT=1 "$root_tool" custom
expect error_shizuku_not_running "root is there, but Shizuku was chosen" "$root_tool" use:shizuku custom
expect error_root_denied "only root" env FAKE_NO_ROOT=1 FAKE_SHIZUKU=ok "$root_tool" use:root custom
got=$(FAKE_SHIZUKU=ok "$root_tool" use:shizuku check use:root check | sed 's/ .*//' | tr '\n' ' ')
[[ $got = "status_ready_shizuku status_ready"* && $got != *shizuku*shizuku* ]]; check $? "from Shizuku to root: $got"
expect error_unknown_version "another One UI" env FAKE_OTHER_VERSION=1 "$root_tool" custom
expect error_no_backup "restore without backup" "$root_tool" restore
echo junk > "$BKP"; expect error_backup_invalid "broken backup" "$root_tool" custom
sed '132s/.*/@a;reboot/' original.txt > "$BKP"; expect error_bad_style "malicious style" "$root_tool" restore
rm "$BKP"; echo 1 > "$LAST"; expect error_bad_palette "broken palette file" "$root_tool" custom
rm "$LAST"; expect error_no_palette "no palette file" "$root_tool" custom
reset; got=$(FAKE_IGNORE=1 "$root_tool" custom); [ "${got%% *}" = error_not_changed ]
check $? "the service ignores the call: $got"
exit $failures
