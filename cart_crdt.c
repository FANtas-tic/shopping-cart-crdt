/*
 * cart_crdt.c
 * OR-Set 型购物车 CRDT 的具体实现
 */
#include <stdio.h>
#include <string.h>
#include "cart_crdt.h"

static int token_equal(const Token *a, const Token *b) {
    return a->node_id == b->node_id && a->seq == b->seq;
}

void cart_init(ShoppingCart *cart, int node_id) {
    cart->add_count = 0;
    cart->remove_set.count = 0;
    cart->node_id = node_id;
    cart->local_seq = 0;
    vv_init(&cart->vv);
}

void cart_add(ShoppingCart *cart, const char *product, int quantity) {
    if (cart->add_count >= MAX_ITEMS) return;

    Entry *e = &cart->add_set[cart->add_count];
    strncpy(e->product, product, NAME_LEN - 1);
    e->product[NAME_LEN - 1] = '\0';
    e->quantity = quantity;

    // 生成唯一标签：本节点编号 + 本地递增序号
    e->token.node_id = cart->node_id;
    e->token.seq = ++cart->local_seq;

    cart->add_count++;
    vv_increment(&cart->vv, cart->node_id);
}

int token_in_remove(const ShoppingCart *cart, const Token *t) {
    for (int i = 0; i < cart->remove_set.count; i++) {
        if (token_equal(&cart->remove_set.tokens[i], t)) return 1;
    }
    return 0;
}

void cart_remove(ShoppingCart *cart, const char *product) {
    // 把该商品当前在 add 集中持有的所有标签加入 remove 集
    for (int i = 0; i < cart->add_count; i++) {
        if (strcmp(cart->add_set[i].product, product) == 0) {
            Token *t = &cart->add_set[i].token;
            if (!token_in_remove(cart, t) && cart->remove_set.count < MAX_TOKENS) {
                cart->remove_set.tokens[cart->remove_set.count++] = *t;
            }
        }
    }
    vv_increment(&cart->vv, cart->node_id);
}

void cart_merge(ShoppingCart *self, const ShoppingCart *other) {
    // 先用版本向量判断两端修改的因果 / 并发关系
    int rel = vv_compare(&self->vv, &other->vv);
    if (rel == 0) {
        printf("  [版本向量] 两端为并发修改，需由 CRDT 自动合并\n");
    } else if (rel == 1) {
        printf("  [版本向量] 本副本因果先于对端，对端更新\n");
    } else {
        printf("  [版本向量] 对端因果先于本副本，本副本更新\n");
    }

    // 1) 合并 remove 集：两边出现过的标签都纳入（并集）
    for (int i = 0; i < other->remove_set.count; i++) {
        if (!token_in_remove(self, &other->remove_set.tokens[i])
            && self->remove_set.count < MAX_TOKENS) {
            self->remove_set.tokens[self->remove_set.count++] = other->remove_set.tokens[i];
        }
    }

    // 2) 合并 add 集：把另一端"标签尚未被删除"的条目搬过来（按标签去重）。
    for (int i = 0; i < other->add_count; i++) {
        const Entry *oe = &other->add_set[i];
        if (token_in_remove(self, &oe->token)) continue; // 该标签已被删

        int found = 0;
        for (int j = 0; j < self->add_count; j++) {
            if (token_equal(&self->add_set[j].token, &oe->token)) {
                found = 1;
                break;
            }
        }
        if (found) continue; // 标签已在本副本

        // 标签不存在则新增一条（同名并发添加视为独立条目）
        if (self->add_count < MAX_ITEMS) {
            self->add_set[self->add_count++] = *oe;
        }
    }

    // 3) 版本向量取分量最大值合并
    VersionVector merged;
    vv_merge(&self->vv, &other->vv, &merged);
    self->vv = merged;
}

int cart_valid_count(const ShoppingCart *cart) {
    int n = 0;
    for (int i = 0; i < cart->add_count; i++) {
        if (!token_in_remove(cart, &cart->add_set[i].token)) n++;
    }
    return n;
}

int cart_relation(const ShoppingCart *self, const ShoppingCart *other) {
    return vv_compare(&self->vv, &other->vv);
}

void cart_print(const ShoppingCart *cart) {
    printf("  版本向量：");
    vv_print(&cart->vv);
    printf("\n  有效商品：");
    int any = 0;
    for (int i = 0; i < cart->add_count; i++) {
        if (token_in_remove(cart, &cart->add_set[i].token)) continue;
        if (any) printf(", ");
        printf("%s x%d", cart->add_set[i].product, cart->add_set[i].quantity);
        any = 1;
    }
    if (!any) printf("(空)");
    printf("\n");
}
