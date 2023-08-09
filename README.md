## Proj-211 LoongArch PCRE2 JIT 支持

- 项目名称：pcre2 函数库的 JIT 代码生成
- 学校：西南大学
- 队名：SWuOS
- 成员：林润泽 张正 张芸峰

### 目标描述

针对 LoongArch 架构编写 PCRE2 正则表达式库的 JIT 支持并对其进行性能优化，具体可以细分为如下环节：

1. 向 `pcre/sljit` 中添加 LoongArch 架构的相关支持
2. 运行 `pcre2_jit_test` 测试验证 JIT 生成代码的正确性
3. 运行性能测试并根据热点代码进行性能调优

### 系统框架分析

PCRE2 可以分为两种不同的模式：普通模式和 JIT 模式，在普通模式下正则表达式会被编译成内部表示，并由 C 语言模拟的虚拟机执行。而在 JIT 模式下，PCRE2 则会借助 sljit 将正则表达式编译为机器的原生指令，并在匹配时执行这些指令序列，即可大幅度加快正则表达式匹配的速度，整体架构如下图所示。

![media1](media/structure.png)

参考其他架构在启用 JIT 之后的表现，获得的性能提升在几倍到数十倍之间，因此在 LoongArch 架构下提供对 PCRE2 JIT 的支持可以大幅改善正则表达式的匹配性能，提升 PHP、Nginx 等依赖于 PCRE2 的项目的使用体验。

### 提交仓库目录和文件描述

- README.md：包含了项目简介和文档编写方式
- pcre2/：包含了 PCRE2 项目的代码库
- pcre2/src/sljit/sljitNativeLOONG_common.c：sljit LoongArch 支持核心代码
- pcre2/src/sljit/sljitNativeLOONG_64.c：sljit LoongArch 64 位架构专属代码
- pcre2/src/pcre2_jit_lsx_inc.h：LoongArch SX 向量指令加速代码
- perf_test：包含了性能测试的程序、测试数据和运行脚本
- build-cross.sh：X86 平台交叉编译脚本
- build-native.sh：LoongArch 平台本机编译脚本
- build-native-dl.sh：LoongArch 平台动态库编译脚本
- build-lsx.sh：LoongArch 平台 LSX SIMD 指令编译脚本

### 环境搭建

```bash
git clone https://gitlab.eduxiji.net/202310635111154/proj211-la-pcre2.git

# 在 LoongArch 架构下
cd proj211-la-pcre2 && ./build-native

# 在 X86 架构下
cd proj211-la-pcre2 && ./build-cross
```

在 X86 下使用编译脚本时，需要提前将交叉工具链添加进 PATH 环境变量中。

### 测试情况

#### 正确性测试

使用脚本编译完成后，在 LoongArch 架构的机器上分别运行 `pcre2` 目录下的 `pcre2_jit_test` 和 `RunTest` 测试，添加了 LoongArch JIT 支持的 PCRE2 可以正常通过全部测试，没有出现段错误和非法指令等问题，证明了 JIT 框架移植的正确性。

![media2](media/pcre2_jit_test.gif)

#### 性能测试

`perf_test` 目录下的 `run-perf-test.sh` 会编译并运行同一目录下的 `benchmark.c` 和 `benchmark-jit.c`，两者会分别测试在关闭和开启 JIT 的情况下，各种正则表达式对同一段文本的匹配速度，测试文本保存在同一目录的 `input_text.txt` 中，数据总大小为 6.6 MiB，内容覆盖了从代码到对话的各种文本类型，测试使用的正则匹配规则见下表，其中包含了邮箱地址、URI、IP 地址等常用正则表达式和一些复杂的递归正则表达式，基本上能够反映 PCRE2 在实际应用中面临的场景。

| 正则表达式                                                                                   | 关闭 JIT (ms) | 开启 JIT (ms) | 加速比 | 匹配次数 |
| -------------------------------------------------------------------------------------------- | ------------- | ------------- | ------ | :------- |
| [\\w\\.+-]+@[\\w\\.-]+\\.[\\w\\.-]+                                                          | 427.41        | 40.75         | 10.48  | 92       |
| [\\w]+://[^/\\s?#]+[^\\s?#]+(?:\\?[^\\s#]*)?(?:#[^\\s]*)?                                    | 391.48        | 40.45         | 9.67   | 5301     |
| (?:(?:25[0-5]\|2[0-4][0-9]\|[01]?[0-9][0-9])\\.){3}(?:25[0-5]\|2[0-4][0-9]\|[01]?[0-9][0-9]) | 42.49         | 13.16         | 3.22   | 5        |
| how to                                                                                       | 15.85         | 11.21         | 1.41   | 38       |
| walk\|get\|she\|make                                                                         | 101.62        | 25.67         | 3.96   | 2929     |
| [Ww]alk\|[Gg]et\|[Ss]he\|[Mm]ake                                                             | 114.39        | 28.11         | 4.07   | 3376     |
| (?:ba\|lu\|ro)+(?:r\|ck)*                                                                    | 102.03        | 28.31         | 3.60   | 26196    |
| \\w+our\\w*                                                                                  | 852.15        | 42.70         | 19.9   | 2491     |
| \\b(?:(?=\\w+ro\\w+)(?=\\w+th\\w+)\\w+hr\\w+)\\b                                             | 519.69        | 78.69         | 6.60   | 21       |
| \b(?(?=\\w+sh)\\w+a\|\\w+uo)\\w+\\b                                                          | 950.77        | 96.02         | 9.90   | 2611     |
| \b\\WX{0,3}(?:(?:V?I{1,3})\|V\|IV\|IX)\\W\\b                                                 | 420.88        | 64.65         | 6.51   | 89       |
| -?-?-?-?-?-?-?-?-?-?-?-----------$                                                           | 7574.55       | 459.03        | 16.50  | 0        |

#### 加速效果展示

我们采用的测试环境是龙芯 3C5000，测试结果如下图所示。横坐标代表各个正则表达式，左侧纵坐标表示匹配耗时，单位为毫秒，右侧纵坐标表示耗时之比，可以看到 JIT 优化带来的极为显著的性能提升，平均带来了数倍的加速效果，在面临常用正则表达式时：如 IP 地址、邮箱地址、URI 等情况下加速比可观。对于正常匹配耗时较长的递归正则表达式更是能带来数十倍的性能提升。

![perf-graph](media/perf-graph.png)

### 比赛过程中的重要进展

- **2023.4.5** 项目启动，在 Makefile.am 和 sljit 中添加了 LoongArch 的相关定义
- **2023.4.7** 将 LoongArch 的寄存器映射至 sljit 的寄存器别名，添加 LoongArch 指令对应的 opcode、寄存器与立即数宏
- **2023.4.26** 通过编译，pcre_jit_test 报错非法指令
  -> 开始痛苦debug
- **2023.4.30** 修复了生成 B 指令立即数的移位问题，由于部分 RISC-V 指令中的寄存器 rs1 rs2 应该对应到 LoongArch 下的 rd rs1，导致部分寄存器的值覆盖了指令中的立即数部分。
- **2023.5.2** condition branch 指令的立即数生成问题
- **2023.5.22** lu12i.w 的立即数问题，参考 RISC-V 的 `load_immediate()` 代码，通过12位的 opcode 与 rd 覆盖了低 12 位的立即数，因此在移植到 LoongArch 时应把立即数右移 12 位再叠加左移生成要放进指令里的立即数
- **2023.5.27** 通过全部 JIT 回归测试
- **2023.5.30** 成功通过 pcre_jit_test 下的全部测试
- **2023.6.18** 进入全国赛阶段一
- **2023.7.15** 修复了动态库无法正常通过测试的问题
- **2023.7.24** 完成了立即数加载部分的优化 确认可以在 Loongnix 下通过全部测试
- **2023.8.8** 完成了 LSX SIMD 向量指令加速的编写 并测得了向量指令在新架构下的加速比

### 后续开发计划

1. 向 sljit 添加 LoongArch 原子指令支持并通过相应测试
2. 针对 LoongArch 指令集的特色对加载立即数部分进行优化，减少生成的指令条数
3. 借助 LoongArch SX 向量指令集加速正则表达式字面量匹配

### 全国赛阶段改进

#### 动态库修复

之前的 PCRE2 JIT 动态库存在问题，需要在配置时开启 `--disable-shared` 选项禁用动态库才能正常通过测试。由于 PCRE2 大部分使用场景均是使用动态库进行调用，因此亟需修复相应的动态库支持。

逐一排查之后，定位到问题出在 `sljit_emit_icall()` 函数中，由于动态编译时不存在静态编译时引入的偏移量，导致函数跳转地址出错，引入 `PCRE2_STATIC` 宏进行条件判断后，该问题排除，可以正常编译出 PCRE2 动态库并通过测试集验证。

#### 立即数加载优化

在上一阶段的代码中，`load_immediate()` 立即数加载函数没有利用上 LoongArch 架构提供的 `lu32i.d` 和 `lu52i.d` 指令，使用这两条指令可以大幅简化立即数的加载，减少生成的指令数量，进而提高运行速度，由于在 JIT 执行过程中会频繁加载立即数，因此该项优化的收益相对较大。

具体来说，由于该函数的初代版本是通过移植 RISC-V 架构实现的，而 RISC-V 架构加载立即数只有 `lui`（12位），需要将立即数拆分，并通过组合 `lui`、`xor`、`add`、`slli` 等指令完成加载过程。但 LoongArch 架构则提供了 `lu12i`、`lu32i`、`lu52i` 三条立即数加载指令，于是我们针该特性对 `load_immediate` 函数生成的指令进行了优化，直接通过 `lu32i` `lu52i` 加载长度较长的立即数以达到上述提到的减少指令数量，改善运行速度的目的。

除此之外，由于 LoongArch 架构下不同版本内核（4.19 和 6.5）使用的默认堆区地址不同，该项优化也能改善 PCRE2 JIT 在使用旧版内核的商业发行版下的兼容性，启用该项优化之后，可以在 Loongnix 和 Loong ArchLinux 下完整通过 PCRE2-8 PCRE2-16 和 PCRE2-32 的 JIT 测试。

![all-tests](media/all-tests.png)

#### SIMD 字面量优化

字面量指的是固定的字符序列，在正则表达式模式中很常见，将字面量与输入进行对比需要一一对比，在仅使用定点指令的情况下，比较次数（生成比较指令的数量）等于字面量的长度，但通过将多个字符串加载到向量寄存器里，就可以通过各个 ISA 提供的 SIMD 指令一次性匹配多个字符，可以改善字面量匹配的速度。

在 PCRE2 中已经提供了对 X86 SSE2、ARM NEON 和 S390X 的向量指令集加速支持，其中 X86 和 S390X 部分的加速代码是直接使用 `sljit_emit_op_custom` 组合向量指令的编码编写，而 ARM NEON 则是使用 `intrinsc` 编写，相对可读性更高，并且更容易调试和复用，因此我们基于 ARM NEON 的 SIMD 加速代码编写了 LoongArch SX 128 位向量指令的加速，支持八位、十六位和三十二位的字符和字符对匹配加速。

需要注意的是，由于 LA464 核的向量访存指令延迟较高，因此不建议在 3A5000、3C5000 等处理器上开启 SIMD 优化，可能会造成性能退化，但 LA664 核大幅改善了向量访存指令的延迟，因此该项优化可以大幅提升在特定场景下的匹配速度，下面是 3A6000 和 3C5000 在相同测试集并均启用 SIMD 优化下的表现对比（表格中只展示了调用 SIMD 指令的测试用例的结果）：

| 测试用例\耗时 | 3A6000 JIT SIMD | 3C5000 JIT SIMD | 匹配次数 | 匹配文本大小 |
| ------------- | --------------- | --------------- | -------- | ------------ |
| how to        | 8.629123 ms     | 162.223401 ms   | 38       | 6.6 MiB      |

![simd-compare](media/simd-compare.png)

可以看到在调用 SIMD 加速的 Case 4 用例中，得益于 LA664 中向量访存速度的改善，3A6000 相比 3C5000 的提升幅度巨大，因此该项优化随着未来架构中对 LSX 指令集的进一步改进，有希望提供更大的性能提升，但在上一代架构的处理器上则更建议关闭 SIMD，使用纯 JIT 以获得最佳的性能表现。

### 参考文献

- _Regular Expression Matching: the Virtual Machine Approach_. (n.d.-b). https://swtch.com/~rsc/regexp/regexp2.html
- *JIT Compiler of PCRE2.* (n.d.). https://zherczeg.github.io/sljit/pcre2_jit.html
- _PCRE Performance Project_. (n.d.). https://zherczeg.github.io/sljit/pcre.html
- Mariomka. (n.d.). _GitHub - mariomka/regex-benchmark: It’s just a simple regex benchmark of different programming languages._ GitHub. https://github.com/mariomka/regex-benchmark
- [龙芯架构文档 (loongson.github.io)](https://loongson.github.io/LoongArch-Documentation/README-CN.html)
