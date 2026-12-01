# GPUtoCPU OS — 研发与学习路线
当前阶段：OS-08 正式 Qwen FP32 引擎集成，单机通过，双节点启动修复待验收。OS-07 计算实验 CI 通过；完整集成与真机仍待验证。
## 需求与目标
基于官方 Linux LTS 构建 x86-64 专用 AI 计算节点系统，兼容 Intel/AMD、4/8/12/16 GB 内存，复用 gputocup 原生 C++ FP32 引擎，支持 Linux/Windows 混合集群。运行无需 Python、Docker、WSL。自动硬件检测、节点发现、认证、调度及故障恢复；支持 U 盘启动，默认不写宿主磁盘。保留安全更新、驱动兼容及回滚。
研究官方实现，自主改进调度、内存、网络算法，不降低模型精度。镜像 100–300 MB、空闲内存 100–200 MB 为探索目标，非实测承诺。
## 阶段计划
每阶段先学原理、阅读源码、记录调用链，再建立基线、实现、测试、评审。CI 栏是待实现的验收要求。
|阶段|开发目标|原理与学习知识点|CI 验收|
|---|---|---|---|
|OS-01|固定官方 LTS tag/commit、工具链、配置、许可证，建立源码索引|C、Git、Kbuild、Kconfig、GPL-2.0、用户态/内核态；init/、scripts/|校验源码版本、配置、许可证、依赖，干净环境构建准备|
|OS-02|原版内核、最小 rootfs、QEMU 启动及基线|BIOS/UEFI、bootloader、initramfs、PID 1、系统调用；init/、arch/x86/boot/|编译 x86-64 内核，QEMU 启动至 shell，串口标记、退出码、超时检查，保存日志|
|OS-03|研究 CPU 调度与实验算法|线程、运行队列、抢占、上下文切换、亲和性、公平调度；kernel/sched/|调度自测、压力、公平性、吞吐、延迟、切换次数；真实机复核|
|OS-04|研究内存管理与低内存推理|页表、TLB、伙伴系统、SLUB、缺页、回收、mmap、NUMA；mm/|MM 自测、4/8/12/16 GB 限额或虚拟机、OOM/回收；RSS/PSS、缺页、加载时间|
|OS-05|研究网络与跨节点通信|TCP、socket、缓冲区、拥塞控制、NAPI、零拷贝；net/、drivers/net/|网络自测、双节点虚拟网络、断连重连、认证失败；RTT、吞吐、CPU 开销；物理网卡复核|
|OS-06|研究 x86 与计算性能|CPUID、SSE/AVX2、缓存层级、一致性、内存带宽、NUMA；arch/x86/|指令集路径、无 AVX2 回退、正确性、性能；真实 Intel/AMD 复核|
|OS-07|自主算法设计与对照实验|perf/ftrace、复杂度、并发、锁、内存屏障、回归分析|每个补丁独立 A/B；同硬件同配置同模型；精度、稳定性、性能门禁；无收益不合并|
|OS-08|集成 C++ 引擎及节点服务|ELF、链接、进程生命周期、服务启动、资源隔离、集群协议|启动、硬件检测、模型推理、Linux/Windows 协议兼容、认证、故障恢复；与固定引擎版本比对|
|OS-09|构建可启动系统镜像、自动化真机测试平台及安全更新回滚|Buildroot、rootfs、GRUB/UEFI、驱动固件、签名、A/B 更新、可信 Runner、测试控制节点|QEMU BIOS/UEFI、宿主磁盘零写入、签名验证、自动部署与测试报告、失败回滚、跨重启恢复；物理验收留 OS-10|
|OS-10|真实 PC 与混合集群验收|物理网络、异构调度、瓶颈分析、长时稳定性|4/8/12/16 GB 真机；单机、2 节点、4 节点及混合系统；断网/重启/长时压力；发布报告|
## CI 规则
- PR 执行源码/配置检查、编译、对应模块自测、QEMU 冒烟。失败不得进入下一阶段；按阶段增加独立工作流。
- 固定内核、工具链、模型哈希、引擎版本、线程数、频率策略、网络拓扑；预热后至少重复 5 次，记录中位数与波动。指标：TTFT、tokens/s、峰值 RSS/PSS、缺页、CPU 利用率、RTT、吞吐。
- 精度使用固定输入的 token 与 logits 对比，容差事先定义，不得降精度换性能。功能、精度、安全、稳定性均通过；性能收益须超过测量噪声，阈值在基线后预先登记。无收益不合并。
- Hosted runner/QEMU 只作为功能验证，不作为物理 CPU、网卡、多机性能最终证据。真机使用隔离可信 self-hosted runner 或人工实验，不运行不可信 PR。缺少真机标记 BLOCKED。
- 每次提交返回 commit SHA、CI run ID/链接、状态、指标、失败原因及下一步。未运行、排队、失败、取消不得标记通过。
## 学习与源码研究
每阶段建立 docs/learning/OS-xx.md，记录学习目标、术语、原理图、官方源码版本及文件/函数、调用链、逐段解释、实验命令、预期与实测、问题答案、自主算法设计、局限及复习题。先解释原理再修改代码。
官方文档：https://docs.kernel.org/
官方稳定源码：https://git.kernel.org/pub/scm/linux/kernel/git/stable/linux.git
## 仓库与交接
main 保存稳定构建与文档；官方源码固定引用或独立镜像；patches/ 保存可审查改动；configs/、scripts/、tests/、docs/learning/、docs/results/、.github/workflows/ 按阶段建立。实验分支 dev/scheduler、dev/memory、dev/network、dev/x86、dev/system 按需创建。每阶段更新首页及报告，注明当前任务、提交、CI、阻塞和下一步。独立于原 gputocup 研发。
## 进度
- [x] OS-01 源码与基础设施
- [x] OS-02 原版基线
- [x] OS-03 调度
- [x] OS-04 内存
- [x] OS-05 网络
- [x] OS-06 x86
- [x] OS-07 自主算法（计算实验 CI）
- [ ] OS-08 引擎集成
- [ ] OS-09 镜像、自动化真机测试平台、安全更新与回滚
- [ ] OS-10 真机验收

OS-06 CI: 46534928882，FP32 通过。OS-07 首批实现按形状与线程校准、执行获胜后端、模拟内存预算；尚未验证真实内存压力、通信及调度集成。
## CPU-specific adaptive optimization requirements
- Memory tiers: 4, 8, 12 and 16 GiB.
- OS-03–OS-07: detect actual CPU vendor, family/model, topology, cache, NUMA, SMT and supported ISA; validate OS-enabled vector state before dispatch.
- Support Intel and AMD; scalar/SSE/AVX/AVX2/AVX-512 paths where supported. Never infer ISA solely from model generation.
- Select affinity, worker count, cache blocking and memory policy using measured workloads; retain safe native fallback. Preserve FP32 model precision and validate numerical correctness.
- Compare native and experimental policies with repeated throughput, latency, fairness and stability tests. QEMU is functional evidence only; physical hardware performance is a separate gate.

OS-07 CI 46537344602: 12/12 FP32 tests. OS-08 first submission: oneDNN-only FP32 two-layer inference smoke test with deterministic synthetic weights, scalar logits reference and invalid-file checks. Not a trained model or production engine; upstream engine integration, node protocol, authentication and recovery remain open. Upstream reference commit c0def95ea0011a7d6434eb6d9ae8621b5f8eac30 (read only).

## OS-09 修订验收范围
详见 [OS-09 自动化测试与更新规范](docs/OS-09-lab.md)。不新增阶段；OS-10 保留真实硬件验收。生产矩阵计算底仓仅 oneDNN FP32。OS-08 Qwen CI 46543096784 单机三次中位 12.5891 tok/s，5/5 token，最大误差 3.69549e-05；双节点 connect 失败，修复 6666964 待验收。不得提前标记 OS-08 或 OS-09 完成。
