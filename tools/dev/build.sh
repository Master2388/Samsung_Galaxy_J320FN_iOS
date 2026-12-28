cd "$(git rev-parse --show-toplevel)"; S=$PWD/out/keep; N=$1
( env J3_WIFI=1 J3_VAR=big J3_GL=2 J3_GPU_TEST=3 J3_BATTERY=1 J3_CPUS=${J3_CPUS:-2} J3_MEM=${J3_MEM:-big} make xnu CROSS=$PWD/.toolchain/arm-gnu-toolchain-13.2.Rel1-darwin-x86_64-arm-none-eabi/bin/arm-none-eabi- </dev/null > $S/make$N.log 2>&1; echo "make $?"; grep -iE 'error|assert|warning' $S/make$N.log | head; grep 'shim core' $S/make$N.log; tail -1 $S/make$N.log ) &
( python3 -m unittest tests/test_tools.py tests/test_var.py tests/test_passcode.py 2>&1 | grep -E '^(Ran|OK|FAILED|FAIL|ERROR)' ) &
( cc -std=gnu99 -Wall -Wextra -Wno-unused-function -fsanitize=address,undefined tests/wcn_test.c -o $S/ct/wcna && $S/ct/wcna; for t in nci hci stuck memmap modemlink passcode passrec aks_listen slowpic timeline motion prox memoprox memostep texstat heicpic figjobs codec sound motor pwroff decr rest chip panel wifipass buttons gpu_id gpu_job touch_decode touchd_slots battery mali rtc flip clock nap tex_fresh wcn; do cc -std=gnu99 -w tests/${t}_test.c -o $S/ct/$t -lm && $S/ct/$t >/dev/null && echo -n "$t ok; " || echo "$t FAILED"; done; python3 tests/glapi_fast_test.py | tail -1; cc -std=gnu99 -O1 -g -Wall -Wextra -fsanitize=thread tests/ctx_life_test.c -o $S/ct/clt && $S/ct/clt; cc -std=gnu99 -O1 -g -Wall -Wextra -fsanitize=address,undefined tests/ctx_life_test.c -o $S/ct/cla && $S/ct/cla; $S/venv/bin/python $S/clocktest.py 2>&1 | tail -1 ) &
( cc -O1 -w -fsanitize=address,undefined tests/softpic_test.c -framework CoreGraphics -framework ImageIO -framework CoreVideo -framework IOSurface -framework CoreFoundation -lz -o $S/ct/softpic && $S/ct/softpic || echo "FAIL softpic" ) &
( cc -Wall -Wextra -Werror -O1 -fsanitize=address,undefined tests/cards_test.c -o $S/ct/cards && $S/ct/cards || echo "FAIL cards" ) &
( cc -std=gnu99 -Wall -Wno-unused-function -Wno-incompatible-pointer-types-discards-qualifiers -fsanitize=address,undefined tests/vib_test.c -framework CoreFoundation -o $S/ct/viba && $S/ct/viba 2>/dev/null ) &
( for t in mali memmap flip; do cc -std=gnu99 -w -DJ3_MEM_MAX tests/${t}_test.c -o $S/ct/${t}_max -lm && $S/ct/${t}_max | tail -1 | sed 's/$/ (1 GB form)/' || echo "FAIL ${t} 1 GB form"; done ) &
wait
python3 -I - <<'P'
import re,os
d=open('out/xnu_flat.bin','rb').read()
h=[l.strip() for f in('tools/iosbin/probe-trust-cache.txt','tools/iosbin/compat-trust-cache.txt') for l in open(f) if re.fullmatch('[0-9a-f]{40}',l.strip())]
mac=bytes.fromhex(open('fw/wifi/mac.txt').read().strip().replace(':',''))
print(len(h),'hashes once:',all(d.count(bytes.fromhex(x))==1 for x in h),'cpus',d.count(b"cpus=%s"%os.environ.get("J3_CPUS","2").encode()),'mem',d.count((0x1eb00000).to_bytes(4,'little')),'v1',d.count(bytes.fromhex('25f00005')),'var',d.count((10264576).to_bytes(4,'little')),'nap',d.count(bytes.fromhex('4ff0ff31cef82c10cef82810')),'fdl',d.count(open('fw/wifi/sc2331_fdl.bin','rb').read()),'path',d.count(b'/usr/share/j3wifi.bin\0'),'address in kernel image:',d.count(mac),'file',len(open('out/j3wifi.bin','rb').read()))
P
cp out/xnu-boot.img $S/base/xnu-boot-run$N.img; ls -l out/xnu-boot.img | awk '{print $5}'
cd "$(git rev-parse --show-toplevel)" && G=$(mktemp -d) && cp $S/s264/lib/M.sqlitedb* $G/ && python3 tests/songsql_test.py $G/M.sqlitedb
