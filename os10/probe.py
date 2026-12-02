"""Read-only Linux host inventory and ISO verification; not bare-metal certification."""
import argparse
import hashlib
import json
import pathlib
import platform
import re
import subprocess
import sys

def verify_iso(path, expected):
    if not re.fullmatch(r"[0-9a-fA-F]{64}", expected):
        raise ValueError("invalid SHA256")
    p = pathlib.Path(path)
    if not p.is_file():
        raise ValueError("ISO must be a regular file")
    h = hashlib.sha256()
    with p.open("rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
    if h.hexdigest() != expected.lower():
        raise ValueError("ISO digest mismatch")
    return h.hexdigest()

def command(*args):
    return subprocess.run(args, capture_output=True, text=True, check=True, timeout=15).stdout

def inventory():
    cpu = json.loads(command("lscpu", "-J"))
    mem = pathlib.Path("/proc/meminfo").read_text()
    total = int(re.search(r"^MemTotal:\s+(\d+)", mem, re.M).group(1))
    disks = json.loads(command("lsblk", "-J", "-b", "-o", "TYPE,SIZE,RO"))
    virtual = subprocess.run(["systemd-detect-virt"], capture_output=True, text=True, timeout=10)
    return {"architecture": platform.machine(), "kernel": platform.release(),
            "cpu": cpu, "memory_kib": total, "storage": disks,
            "boot_mode": "uefi" if pathlib.Path("/sys/firmware/efi").is_dir() else "bios",
            "virtualization": virtual.stdout.strip() or "unknown",
            "evidence": "host_inventory_only", "physical_acceptance": "BLOCKED"}

def main():
    p = argparse.ArgumentParser()
    p.add_argument("--iso", required=True)
    p.add_argument("--sha256", required=True)
    args = p.parse_args()
    try:
        digest = verify_iso(args.iso, args.sha256)
        report = inventory()
        report["iso_sha256"] = digest
        report["status"] = "inventory_pass"
        print(json.dumps(report, indent=2))
        return 0
    except (OSError, ValueError, RuntimeError, subprocess.SubprocessError, AttributeError) as exc:
        print(json.dumps({"status": "failure", "error": str(exc), "physical_acceptance": "BLOCKED"}))
        return 1

if __name__ == "__main__":
    sys.exit(main())
