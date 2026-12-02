# OS-10A first increment
Read-only Linux control-host inventory and SHA256 verification. Run on an authorized Ubuntu control host as an ordinary user:
```
python3 os10/probe.py --iso /path/to/gputocup-os.iso --sha256 EXPECTED_SHA256
```
Obtain the expected digest from the trusted OS-09 build artifact separately. SHA256 integrity is not signature authentication. The hosted CI uses a synthetic file, not a bootable ISO. Inventory does not certify physical hardware, boot, or disk non-modification. No mount, reboot, deployment, block-device write or arbitrary remote commands are implemented. Python is for the existing Linux control host only; the target OS agent remains native C++. Next increments: authenticated fixed-task control protocol, persistent task state and timeouts, physical host enrollment, then separately authorized boot testing. All physical acceptance remains BLOCKED.
