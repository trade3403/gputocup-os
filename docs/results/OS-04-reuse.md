# OS-04 tensor reuse
CI https://github.com/trade3403/gputocup-os/actions/runs/46450825298
Verified malloc library identities. Direct/reuse median ms and RSS KiB: glibc 36.4138/26.2459, 137084/139124; jemalloc 39.06/26.1458, 142484/142656; mimalloc 26.4649/26.0224, 170200/139036. All checks passed. Reuse promising; differences among reuse allocators below 1%. Retain configurable allocator; no production winner. Fixed-size synthetic workload only. Next mixed lifetimes and 4/8/12/16 GiB budget tests before physical acceptance.
