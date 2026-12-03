#include "common.h"
#include "include_asm.h"

typedef struct RefNode {
    /* 0x0 */ s32 key;
    /* 0x4 */ struct RefNode *prev;
    /* 0x8 */ struct RefNode *next;
    /* 0xC */ u16 count;
} RefNode;

typedef struct {
    /* 0x0 */ u16 elemSize;
    /* 0x2 */ u16 growStep;
    /* 0x4 */ u16 count;
    /* 0x6 */ u16 pad;
    /* 0x8 */ u8 *data;
} DynArray;

void *memcpy(void *, const void *, size_t);
void *Memory_Alloc(s32 size);
s32 Memory_Free(void *);

DynArray *Array_New(s16 elemSize, s16 growStep) {
    DynArray *a = Memory_Alloc(sizeof(DynArray));

    memset(a, 0, sizeof(DynArray));
    a->elemSize = elemSize;
    a->growStep = growStep;
    return a;
}

void Array_Free(DynArray *v) {
    if (v->data != NULL) {
        Memory_Free(v->data);
    }
    Memory_Free(v);
}

void *Array_Push(DynArray *v) {
    u8 *n;

    if (v->count % v->growStep == 0) {
        n = Memory_Alloc(v->elemSize * (v->count + v->growStep));
        memcpy(n, v->data, v->elemSize * v->count);
        Memory_Free(v->data);
        v->data = n;
    }
    return v->data + v->elemSize * v->count++;
}

/* Removes element i. Note: when shrinking, the tail goes to n + i rather than n + elemSize * i (original behavior). */
void Array_Remove(DynArray *v, u16 i) {
    u8 *n;
    u16 j;

    if ((v->count - 1) % v->growStep == 0) {
        n = Memory_Alloc(v->elemSize * (v->count - 1));
        memcpy(n, v->data, v->elemSize * i);
        memcpy(n + i, v->data + v->elemSize * (i + 1), v->elemSize * v->count - i - 1);
        Memory_Free(v->data);
        v->data = n;
    } else {
        for (j = i + 1; j < v->count; j++) {
            memcpy(v->data + v->elemSize * (j - 1), v->data + v->elemSize * j, v->elemSize);
        }
    }
    v->count--;
}

u8 *Array_At(DynArray *v, u16 i) {
    return v->data + v->elemSize * i;
}

u16 Array_Count(DynArray *v) {
    return v->count;
}

void *RefList_New(void) {
    void *p = Memory_Alloc(4);

    memset(p, 0, 4);
    return p;
}

void RefList_Free(RefNode **list) {
    RefNode *n;
    RefNode *next;

    next = *list;
    n = next;
    while (next != NULL) {
        next = next->next;
        Memory_Free(n);
        n = next;
    }
    Memory_Free(list);
}

void RefList_Add(RefNode **list, s32 key) {
    RefNode *n;

    for (n = *list; n != NULL; n = n->next) {
        if (n->key == key) {
            break;
        }
    }
    if (n == NULL) {
        n = Memory_Alloc(sizeof(RefNode));
        n->key = key;
        n->prev = NULL;
        n->next = *list;
        n->count = 0;
        *list = n;
        if (n->next != NULL) {
            n->next->prev = n;
        }
    }
    n->count++;
}

void RefList_Release(RefNode **list, s32 key) {
    RefNode *n;

    for (n = *list; n != NULL; n = n->next) {
        if (n->key == key) {
            break;
        }
    }
    if (n != NULL) {
        if (--n->count == 0) {
            if (n->next != NULL) {
                n->next->prev = n->prev;
            }
            if (n->prev != NULL) {
                n->prev->next = n->next;
            }
            if (n == *list) {
                *list = n->next;
            }
            Memory_Free(n);
        }
    }
}
