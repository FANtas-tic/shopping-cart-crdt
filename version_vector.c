/*
 * version_vector.c
 * 版本向量的具体实现
 */
#include <stdio.h>
#include "version_vector.h"

void vv_init(VersionVector *vv) {
    vv->size = 0;
}

long vv_get(const VersionVector *vv, int node_id) {
    for (int i = 0; i < vv->size; i++) {
        if (vv->entries[i].node_id == node_id) {
            return vv->entries[i].counter;
        }
    }
    return 0;
}

void vv_increment(VersionVector *vv, int node_id) {
    for (int i = 0; i < vv->size; i++) {
        if (vv->entries[i].node_id == node_id) {
            vv->entries[i].counter++;
            return;
        }
    }
    // 该节点首次出现，新增一条
    vv->entries[vv->size].node_id = node_id;
    vv->entries[vv->size].counter = 1;
    vv->size++;
}

int vv_compare(const VersionVector *a, const VersionVector *b) {
    int a_le_b = 1; // a 各分量是否都 <= b
    int b_le_a = 1; // b 各分量是否都 <= a

    // 检查 a -> b：遍历 a 的每个节点，与 b 比较
    for (int i = 0; i < a->size; i++) {
        if (a->entries[i].counter > vv_get(b, a->entries[i].node_id)) {
            a_le_b = 0;
            break;
        }
    }
    // 检查 b -> a：遍历 b 的每个节点，与 a 比较
    for (int i = 0; i < b->size; i++) {
        if (b->entries[i].counter > vv_get(a, b->entries[i].node_id)) {
            b_le_a = 0;
            break;
        }
    }

    if (a_le_b && !b_le_a) return 1;   // a 先于 b
    if (b_le_a && !a_le_b) return -1; // b 先于 a
    return 0;                          // 并发或相等
}

void vv_merge(const VersionVector *a, const VersionVector *b, VersionVector *dest) {
    vv_init(dest);
    // 收集 a 中出现过的所有节点，每个分量取与 b 的最大值
    for (int i = 0; i < a->size; i++) {
        if (dest->size >= MAX_NODES) break;
        int id = a->entries[i].node_id;
        long m = a->entries[i].counter;
        long cb = vv_get(b, id);
        if (cb > m) m = cb;
        dest->entries[dest->size].node_id = id;
        dest->entries[dest->size].counter = m;
        dest->size++;
    }
    // 补充 b 中独有的节点
    for (int i = 0; i < b->size; i++) {
        if (dest->size >= MAX_NODES) break;
        if (vv_get(a, b->entries[i].node_id) == 0) {
            dest->entries[dest->size].node_id = b->entries[i].node_id;
            dest->entries[dest->size].counter = b->entries[i].counter;
            dest->size++;
        }
    }
}

void vv_print(const VersionVector *vv) {
    printf("[");
    for (int i = 0; i < vv->size; i++) {
        if (i > 0) printf(", ");
        printf("%d:%ld", vv->entries[i].node_id, vv->entries[i].counter);
    }
    printf("]");
}
