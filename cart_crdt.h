/*
 * cart_crdt.h
 * 购物车 CRDT（OR-Set 观察删除集）模块
 *
 * 设计思路（OR-Set）：
 * - 每一次"添加商品"都生成一个全局唯一标签 token（由 节点编号 + 序号 组成）。
 * - add 集：记录当前仍存在的 元素-标签；
 * - remove 集：记录被删除时所看到的全部标签。
 * - 合并时：有效元素 = add 集中"标签未出现在 remove 集"的项。
 *   这样不会误删并发期间另一端新加的商品（标签不同，不会被移除）。
 *
 * 每个副本还带一个版本向量，记录自己的修改历史。
 */
#ifndef CART_CRDT_H
#define CART_CRDT_H

#include "version_vector.h"

#define MAX_TOKENS 64
#define MAX_ITEMS  32
#define NAME_LEN   32

typedef struct {
    int node_id;      // 生成该标签的节点
    long seq;         // 该节点内的递增序号
} Token;

typedef struct {
    Token tokens[MAX_TOKENS];
    int count;
} TokenSet;

typedef struct {
    char product[NAME_LEN]; // 商品名 / 商品 ID
    int quantity;           // 数量
    Token token;            // 本次添加对应的唯一标签
} Entry;

typedef struct {
    Entry add_set[MAX_ITEMS];    // 添加集（当前候选元素）
    int   add_count;
    TokenSet remove_set;         // 删除集（被移除的标签）
    VersionVector vv;            // 版本向量
    int node_id;                 // 本副本编号
    long local_seq;              // 本副本本地序号，用于生成 token
} ShoppingCart;

/* 初始化购物车副本 */
void cart_init(ShoppingCart *cart, int node_id);

/* 本地添加商品（含数量），版本向量自增 */
void cart_add(ShoppingCart *cart, const char *product, int quantity);

/* 本地删除指定商品：把它当前持有的全部标签记入 remove 集 */
void cart_remove(ShoppingCart *cart, const char *product);

/* 两个副本合并：把 other 合并进 self（结果写回 self），版本向量取合并 */
void cart_merge(ShoppingCart *self, const ShoppingCart *other);

/* 判断标签是否在删除集中 */
int token_in_remove(const ShoppingCart *cart, const Token *t);

/* 打印当前有效购物车（已剔除被删除标签） */
void cart_print(const ShoppingCart *cart);

/* 统计当前有效商品种类数（用于收敛一致性校验） */
int cart_valid_count(const ShoppingCart *cart);

/*
 * 比较两副本版本向量关系（供合并时判断是否并发）：
 *  返回  1：self 因果先于 other
 *  返回 -1：other 因果先于 self
 *  返回  0：两端并发修改（或版本一致）
 */
int cart_relation(const ShoppingCart *self, const ShoppingCart *other);

#endif
