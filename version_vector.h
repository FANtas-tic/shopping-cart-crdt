/*
 * version_vector.h
 * 版本向量（Version Vector）模块
 * 用于判断两条修改之间是"因果先后"还是"并发关系"，并用于合并取各分量最大值。
 */
#ifndef VERSION_VECTOR_H
#define VERSION_VECTOR_H

#define MAX_NODES 8

typedef struct {
    int node_id;   // 副本 / 节点编号（0,1,2,...）
    long counter;  // 该节点的版本计数
} VVEntry;

typedef struct {
    VVEntry entries[MAX_NODES];
    int size;
} VersionVector;

/* 初始化空版本向量 */
void vv_init(VersionVector *vv);

/* 本地执行一次修改：本节点计数 +1 */
void vv_increment(VersionVector *vv, int node_id);

/* 取某节点当前计数，不存在则返回 0 */
long vv_get(const VersionVector *vv, int node_id);

/*
 * 比较两个版本向量：
 * 返回  1：a 因果先于 b（a ≤ b，且不相等）
 * 返回 -1：b 因果先于 a（b ≤ a，且不相等）
 * 返回  0：a 与 b 并发（互不包含），或相等
 */
int vv_compare(const VersionVector *a, const VersionVector *b);

/* 合并两个版本向量：每个节点分量取最大值，结果存入 dest */
void vv_merge(const VersionVector *a, const VersionVector *b, VersionVector *dest);

/* 打印版本向量，如 [0:3, 1:2] */
void vv_print(const VersionVector *vv);

#endif
