# OS-04 allocator baseline
CI https://github.com/trade3403/gputocup-os/actions/runs/46450456827
Median ms / peak RSS KiB / minor faults: glibc 49.6465 / 136876 / 266129; jemalloc 49.8834 / 142120 / 275080; mimalloc 28.2477 / 169944 / 41733. All FP32 checks passed. Hosted synthetic workload only; preload identity must be explicitly verified in next experiment. Compare reusable tensor buffers with direct allocation under each allocator, including retained memory and mixed lifetimes. No production winner yet.
