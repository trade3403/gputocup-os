# OS-03 scheduler comparison

Compare A: Linux default; B: fixed logical CPU affinity; C: hwloc physical-core-first placement; D: adaptive policy selecting placement from measured workload and topology. C is a policy using hwloc, not an upstream hwloc scheduler. D must be implemented before claiming four-way results.

Use identical FP32 matrix/vector workloads, input seed, compiler flags, worker count, CPU mask and frequency settings. Verify against reference with predefined tolerance. Warm up, randomize order, repeat at least five times, report median, range, throughput, latency, context switches and migrations where available. Record CPU model, topology, RAM and environment. Separate 4/8/12/16 GiB and Intel/AMD physical tests from hosted CI. Adaptive calibration uses separate trials from evaluation; report calibration overhead. Retain default unless improvement exceeds noise and correctness/stability gates pass. No kernel changes without measured bottleneck.
