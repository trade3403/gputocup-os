# OS-03 FP32 placement
CI: https://github.com/trade3403/gputocup-os/actions/runs/46449735143
Commit: 984f095ba4c68fd6f2fe6e2da1de479887767afb
Median ms: default 3.89949, fixed 3.92007, physical-first 3.937, adaptive 3.91383. Adaptive chose default. All validation passed. Differences below 1%; hosted runner scalar accumulation only, not model inference. Retain Linux default; no kernel patch justified. Next: matrix and memory-bandwidth workload comparison, then physical validation. OS-04 may proceed independently after recording remaining physical gate; do not claim OS-03 physical acceptance.
