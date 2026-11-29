# 购物车 CRDT 实验（版本向量 + 冲突合并）

> 仓库地址：https://github.com/FANtas-tic/shopping-cart-crdt

## 获取代码
```bash
git clone https://github.com/FANtas-tic/shopping-cart-crdt.git
cd shopping-cart-crdt
```

## 场景
购物车服务部署在多个网络分区，同一用户可能同时使用手机端和电脑端并发修改购物车。
分区期间两端离线各自增删商品，恢复后需要自动合并，不能用"后写覆盖先写"导致一端新加商品丢失。

本实验基于 **CRDT（OR-Set 观察删除集）+ 版本向量（Version Vector）** 实现冲突合并，
验证两端副本最终收敛到一致状态。

## 技术要点
- **CRDT（OR-Set）**：每次添加生成全局唯一标签 token，分添加集 / 删除集；合并时有效元素 = 添加集中标签未被删除的项。
- **版本向量**：记录各副本修改历史，本地修改自增，合并取各分量最大值，用于判断因果先后 / 并发关系。
- **冲突合并**：删除集取并集、添加集取并集、按标签剔除已删项、同名商品数量单调累加。

## 目录结构
```
shopping-cart-crdt/
├── main.c              # 场景编排：双副本并发修改、合并、一致性校验
├── cart_crdt.h/.c      # 购物车 OR-Set CRDT 结构与合并逻辑
├── version_vector.h/.c # 版本向量实现
├── Makefile            # 编译脚本
├── Dockerfile          # 容器化运行环境（gcc 编译 + 运行演示）
└── README.md
```

## 编译运行（Linux / Git Bash）
```bash
make
./cart
```

或直接用 gcc：
```bash
gcc main.c version_vector.c cart_crdt.c -o cart
./cart
```

## 使用 Docker 运行（无需本地安装 gcc）
```bash
docker build -t shopping-cart-crdt .
docker run --rm shopping-cart-crdt
```

Dockerfile 基于 `gcc:13` 镜像，构建时自动执行 `make` 编译，容器启动后直接运行 `./cart` 复现分区合并场景。

## 预期输出示例
程序先打印分区期间两端各自的购物车，再打印双向合并后的结果，
最后校验两端有效商品种类一致，输出"最终收敛一致：是 (一致)"。
