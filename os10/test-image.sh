#!/usr/bin/env bash
set -euo pipefail
root="$PWD"
cert="$OS10_TEST_CERTS"
out="$root/out/os10-image"
fingerprint=$(openssl x509 -in "$cert/client.pem" -outform DER | sha256sum | cut -d' ' -f1)
python3 os10/control.py serve --host 127.0.0.1 --port 8443 --ca "$cert/ca.pem" --cert "$cert/server.pem" --key "$cert/server.key" --allow "$fingerprint" --db "$out/tasks.sqlite" > "$out/controller.log" 2>&1 &
pid=$!
trap 'kill "$pid" 2>/dev/null || true' EXIT
sleep 1
kill -0 "$pid"
cd "$out"
sha256sum -c SHA256SUMS
dd if=/dev/urandom of=sentinel.raw bs=1M count=16 status=none
sha256sum sentinel.raw > sentinel.sha
for mode in bios uefi; do
  args=()
  if [ "$mode" = uefi ]; then
    firmware="$(dpkg -L ovmf | awk '/\/OVMF_CODE(_4M)?\.fd$/ && !found {print; found=1}')"
    test -r "$firmware"
    args=(-drive "if=pflash,format=raw,readonly=on,file=$firmware")
  fi
  rc=0
  timeout 180 qemu-system-x86_64 -machine q35 -accel tcg -cpu max -smp 2 -m 4096 -display none -serial stdio -no-reboot "${args[@]}" -cdrom gputocup-os.iso -boot d -drive file=sentinel.raw,format=raw,if=virtio,readonly=on -nic user,model=virtio-net-pci | tee "$mode.log" || rc=$?
  test "$rc" = 0 || { test "$rc" = 124 && grep -Fq 'System halted instead' "$mode.log"; }
  grep -Eq "^OS09_HARDWARE boot=$mode[[:space:]]*$" "$mode.log"
  grep -Eq '^OS09_HARDWARE_PASS[[:space:]]*$' "$mode.log"
  grep -Eq '^OS09_RELEASE_FP32_PASS[[:space:]]*$' "$mode.log"
  grep -Eq '^OS10_AGENT_REPORT_PASS[[:space:]]*$' "$mode.log"
  grep -Eq '^OS09_RELEASE_BOOT_PASS[[:space:]]*$' "$mode.log"
  sha256sum -c sentinel.sha
done
python3 - <<'PY'
import sqlite3,json
with sqlite3.connect('tasks.sqlite') as db:
    rows=db.execute("select id,state,report from tasks where owner like 'agent:%' order by id").fetchall()
assert [r[0] for r in rows]==['qemu-bios','qemu-uefi'],rows
reports={}
for ident,state,raw in rows:
    r=json.loads(raw)
    assert state=='completed' and r['evidence']=='agent_self_report'
    assert r['physical_acceptance']=='BLOCKED' and r['memory_kib']>0 and r['logical_cpus']==2
    reports[ident]=r
with open('guest-reports.json','w') as f:
    json.dump(reports,f,indent=2)
print('OS10_QEMU_REPORTS_VERIFIED')
PY
