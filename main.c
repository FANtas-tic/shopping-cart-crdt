/*
 * main.c
 * 场景：购物车服务网络分区，同一用户手机端(节点0) 与 电脑端(节点1) 并发修改，
 *       分区结束后通过 CRDT(OR-Set) + 版本向量做冲突合并，验证最终收敛一致。
 *
 * 流程：
 *   1. 先在手机端建立基线商品，同步到电脑端（分区前两端一致）；
 *   2. 网络分区：两端离线，各自并发增删商品；
 *   3. 分区恢复：双向合并；
 *   4. 校验两副本有效商品是否收敛一致。
 *
 * 编译（Linux / Git Bash）：
 *   gcc main.c version_vector.c cart_crdt.c -o cart
 * 运行：
 *   ./cart
 */
#include <stdio.h>
#include "cart_crdt.h"

int main(void) {
    ShoppingCart phone, pc;
    cart_init(&phone, 0); // 手机端，节点 0
    cart_init(&pc, 1);    // 电脑端，节点 1

    /* ---------- 第一步：分区前，先建立共同基线并同步 ---------- */
    cart_add(&phone, "牛奶", 2);   // 手机端先加牛奶
    cart_merge(&pc, &phone);       // 同步到电脑端，此时两端一致

    printf("===== 分区前基线（两端一致）=====\n");
    printf("手机端：\n"); cart_print(&phone);
    printf("电脑端：\n"); cart_print(&pc);

    /* ---------- 第二步：网络分区，两端离线并发修改 ---------- */
    // 手机端操作
    cart_add(&phone, "面包", 1);   // 手机新加面包
    cart_add(&phone, "牛奶", 1);   // 手机把牛奶数量加到 3

    // 电脑端操作（并发，不互通）
    cart_add(&pc, "鸡蛋", 1);      // 电脑新加鸡蛋
    cart_remove(&pc, "牛奶");      // 电脑把牛奶删掉

    printf("\n----- 分区期间：手机端购物车 -----\n");
    cart_print(&phone);
    printf("\n----- 分区期间：电脑端购物车 -----\n");
    cart_print(&pc);

    /* ---------- 第三步：分区恢复，双向合并 ---------- */
    cart_merge(&phone, &pc);       // 把电脑端改动并入手机端
    cart_merge(&pc, &phone);       // 再把手机端合并回电脑端，保证收敛

    printf("\n===== 合并后 =====\n");
    printf("手机端：\n"); cart_print(&phone);
    printf("电脑端：\n"); cart_print(&pc);

    /* ---------- 第四步：一致性校验 ---------- */
    int same = (cart_valid_count(&phone) == cart_valid_count(&pc));
    printf("\n===== 校验 =====\n");
    printf("两端有效商品种类：手机=%d, 电脑=%d\n",
           cart_valid_count(&phone), cart_valid_count(&pc));
    printf("最终收敛一致：%s\n", same ? "是 (一致)" : "否 (不一致)");

    return same ? 0 : 1;
}
