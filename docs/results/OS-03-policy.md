# OS-03 policy baseline

CI run: https://github.com/trade3403/gputocup-os/actions/runs/46442485127
Commit: a1af93012e28cdc7a41574232e3c6b773d28cf47

QEMU, two workers, 16 MiB SHA-256 per worker. Unpinned seconds: 1.44, 1.52, 1.35. Pinned: 1.37, 1.36, 1.35. Mean reduction 5.34%; all twelve observed digests identical. Three trials only; not an AI or physical CPU benchmark. No kernel modification or proven speedup.

## Next experiment
Implement native C/C++ topology-aware worker selection using allowed CPU affinity mask, CPUID and sysfs topology; prefer distinct physical cores before SMT siblings, fall back to allowed logical CPUs when topology unavailable. Compare default, static affinity and adaptive affinity on identical FP32 workloads, verify output against reference, at least five trials, report median and variation. Keep native fallback. Test sparse CPU masks, missing topology, Intel/AMD and 4/8/12/16 GiB tiers. Physical performance remains blocked until hardware tests. Do not modify kernel scheduler until user-space baseline establishes a bottleneck.
