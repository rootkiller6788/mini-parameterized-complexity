# Mini Parameterized Complexity（迷你参数化复杂性）

**从零开始、零依赖的 C 语言实现**，涵盖参数化复杂性理论的核心成果。每个模块对应 MIT、Stanford、CMU 等顶尖大学的研究生课程，将 FPT 可解性、W-层次、树宽、核化、双向维度理论、Courcelle 定理以及基于 ETH 的下界等基础理论转化为可运行的 C 代码，实现理论与实践的桥接。

## 子模块总览

| 子模块 | 主题 | 参考课程 |
|-----------|--------|-------------|
| [mini-bidimensionality-theory](mini-bidimensionality-theory/) | 双向维度元定理、网格子式定理、Baker 技术的 EPTAS 方案、平面图上的次指数 FPT 算法 | MIT 6.890, Stanford CS254 |
| [mini-courcelle-theorem-mso](mini-courcelle-theorem-mso/) | Courcelle 定理、MSO 逻辑在有界树宽图上的线性时间判定、MSO2 表达能力 | MIT 6.890, CMU 15-751 |
| [mini-exponential-time-hypothesis](mini-exponential-time-hypothesis/) | ETH/SETH 猜想、稀疏化引理、细粒度复杂性、ETH 对参数化问题的推论 | MIT 6.890, Stanford CS254 |
| [mini-fpt-tractability](mini-fpt-tractability/) | FPT 算法设计：有界搜索树、核化、颜色编码、迭代压缩、树宽动态规划 | MIT 6.890, CMU 15-751 |
| [mini-kernelization-theory](mini-kernelization-theory/) | 核化算法、冠归约（Crown Reduction）、太阳花引理、核大小下界、多项式核 | MIT 6.890, UT CS395T |
| [mini-lower-bounds-for-kernels](mini-lower-bounds-for-kernels/) | 核化下界、AND/OR 合成、交叉合成、Dell–van Melkebeek 紧下界框架 | MIT 6.890, Stanford CS254 |
| [mini-treewidth-pathwidth](mini-treewidth-pathwidth/) | 树宽与路宽计算、树分解上的动态规划、Bodlaender 线性时间算法、Courcelle 定理应用 | MIT 6.890, CMU 15-751 |
| [mini-w-hierarchy-completeness](mini-w-hierarchy-completeness/) | W[1]/W[2]/W[t] 层次、参数化完全性、FPT 归约、电路纬宽（weft）、W[1] ≠ FPT 猜想 | MIT 6.890, UT CS395T |

## 设计理念

- **零外部依赖** — 纯 C（C99/C11），仅使用 `libc` 和 `libm`
- **模块自包含** — 每个目录自带 `Makefile`、`include/`、`src/`、`examples/`、`demos/`、`tests/`
- **理论到代码的映射** — 每个模块包含 `docs/` 目录，内有课程对齐说明与知识覆盖报告
- **证明即代码** — FPT 算法、核化归约、W-层次完全性证明和树宽动态规划均为可执行、可验证的代码实现

## 构建方式

每个模块相互独立。进入模块目录后运行：

```bash
cd mini-bidimensionality-theory
make all    # 构建全部
make test   # 运行测试
```

需要 **GCC** 和 **GNU Make**。

## 项目结构

```
mini-parameterized-complexity/
├── mini-bidimensionality-theory/       # 网格子式定理、Baker 技术、平面图次指数 FPT
├── mini-courcelle-theorem-mso/         # Courcelle 定理、MSO 逻辑、有界树宽线性时间判定
├── mini-exponential-time-hypothesis/   # ETH 与 SETH、稀疏化引理、细粒度复杂性传递
├── mini-fpt-tractability/              # 有界搜索树、颜色编码、迭代压缩、参数化归约
├── mini-kernelization-theory/          # 冠归约、太阳花引理、核大小界、等价定理
├── mini-lower-bounds-for-kernels/      # AND/OR 合成、交叉合成、Dell–van Melkebeek 紧下界
├── mini-treewidth-pathwidth/           # 树宽与路宽、树分解 DP、Bodlaender 算法
└── mini-w-hierarchy-completeness/      # W[1]–W[t] 层次、参数化完全性、电路纬宽、FPT 归约
```

## 许可证

MIT
