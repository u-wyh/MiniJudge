# MiniJudge

一个面向 Linux 的 C++17 教学判题器。它编译提交源码，运行测试点并比较输出，可用来学习 AC、WA、CE、RE 和 TLE 的判定过程。

## 命令行演示

需要 Linux、GNU Make 和支持 C++17 的 g++。在仓库根目录运行：

```sh
make
./minijudge examples/ac.cpp tests/input.txt tests/answer.txt
./minijudge examples/ac.cpp problems/1001
```

第一条判题命令报告单个测试点的 `Result: AC`，第二条报告整道题的 `Final: AC`。把 `examples/ac.cpp` 换成 `examples/wa.cpp` 可以观察输出不匹配时的结果。

多测试点目录使用从 1 开始的连续编号，每项提供成对的 `.in` 和 `.out`。遇到缺号或缺失配对文件时，判题器报告 `CONFIG_ERROR` 并指出缺失项。

## 代码与示例

| 位置 | 内容 |
| --- | --- |
| [src/](src/) · [include/](include/) | 编译、运行、资源限制、答案比较与配置解析 |
| [examples/](examples/) · [tests/](tests/) | 可判定提交和单测试点样例 |
| [problems/](problems/) | 多测试点题目及配置 |
| [web/](web/) | 本地 Flask 演示界面 |
| [实现与迭代记录](docs/implementation-notes.md) | 接口说明、资源限制、配置格式与回归命令 |

仅在隔离的本地环境中运行自己编写或信任的示例代码。项目的资源限制与执行边界见 [运行限制](docs/implementation-notes.md#15-当前阶段限制)。
