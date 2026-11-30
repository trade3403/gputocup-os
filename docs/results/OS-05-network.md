# OS-05 network
CI https://github.com/trade3403/gputocup-os/actions/runs/46454715581
Throughput MiB/s for 4/64/1024 KiB: native contiguous TCP 118.243/1040.26/1631.57; OpenMPI TCP 166.204/1046.44/2403.45; UCX TCP 193.125/744.003/855.303; UCX shared memory 2398.53/3610.34/3581.62. All payload checks passed. Shared memory is local only. TCP candidates require physical LAN tests; no production winner. Native thread vs MPI process and warmup differences limit comparability. CPU usage and physical acceptance pending. Proceed to OS-06.
