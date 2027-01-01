/* Joins library.c to the page in docs/. Built for WebAssembly, where there is no
   C library, so the few functions it needs are written here. */
#include "library.h"
#include <stddef.h>

#define OUT(name) __attribute__((export_name(#name))) name
#define MOST 60

/* ---------- A very small C library ---------- */

typedef struct Gap { size_t size; struct Gap *next; } Gap;
extern unsigned char __heap_base;
static unsigned char *end;
static Gap *gaps;

void *malloc(size_t size) {
    size = (size + 15) & ~(size_t)15;
    for (Gap **g = &gaps; *g; g = &(*g)->next)
        if ((*g)->size == size) { Gap *found = *g; *g = found->next; return (char *)found + 16; }
    if (!end) end = (unsigned char *)(((size_t)&__heap_base + 15) & ~(size_t)15);
    size_t need = (size_t)end + size + 16, have = (size_t)__builtin_wasm_memory_size(0) << 16;
    if (need > have && __builtin_wasm_memory_grow(0, ((need - have) >> 16) + 1) == (size_t)-1) return NULL;
    Gap *g = (Gap *)end;
    g->size = size;
    end += size + 16;
    return (char *)g + 16;
}
void free(void *p) { if (p) { Gap *g = (Gap *)((char *)p - 16); g->next = gaps; gaps = g; } }
size_t strlen(const char *s) { size_t n = 0; while (s[n]) n++; return n; }
int strcmp(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return (unsigned char)*a - (unsigned char)*b; }
void *memcpy(void *to, const void *from, size_t n) { for (size_t i = 0; i < n; i++) ((char *)to)[i] = ((const char *)from)[i]; return to; }
void *memmove(void *to, const void *from, size_t n) {
    if (to < from) return memcpy(to, from, n);
    while (n--) ((char *)to)[n] = ((const char *)from)[n];
    return to;
}
void *memset(void *to, int c, size_t n) { for (size_t i = 0; i < n; i++) ((char *)to)[i] = (char)c; return to; }

/* ---------- What the page can call ---------- */

static int steps[3 * 8192], step_count;
static char words[2][256];
static Book *row[MOST], fresh;
static int row_count;

static void note(int step, int a, int b) {
    if (step_count == 8192) return;
    int *s = &steps[3 * step_count++];
    s[0] = step; s[1] = a; s[2] = b;
}

int  *OUT(step_list)(void) { return steps; }
int   OUT(step_total)(void) { return step_count; }
char *OUT(word)(int i) { return words[i & 1]; }

int OUT(line_up)(void) {
    row_count = 0;
    for (Node *n = shelf; n && row_count < MOST; n = n->next) row[row_count++] = n->book;
    return row_count;
}
int OUT(start)(void) { on_step = note; load_samples(); return line_up(); }
int OUT(id_at)(int i) { return row[i]->id; }
void OUT(trade)(int i, int j) { Book *t = row[i]; row[i] = row[j]; row[j] = t; }

const Book *OUT(book)(int id) { const Book *b = tree_find(id); step_count = 0; return b; }
const char *OUT(genre)(int i) { return genres[i]; }
int OUT(door)(int i, int side) { return i < door_count ? doors[i][side] : -1; }

int OUT(add)(int id, float price, int genre) {
    if (library_count() >= MOST) return 0;
    fresh = (Book){.id = id, .price = price, .genre = genre, .available = 1};
    for (int i = 0; i < 99; i++) if (!(fresh.title[i] = words[0][i])) break;
    for (int i = 0; i < 79; i++) if (!(fresh.author[i] = words[1][i])) break;
    return library_add(fresh) ? line_up() : 0;
}
int  OUT(take_away)(int id) { library_remove(id); return line_up(); }
void OUT(lend)(int id, int available) { Book *b = tree_find(id); if (b) b->available = available; }

/* `keep` 0 sorts a copy, for the race. */
int OUT(sort)(int how, int key, int keep) {
    Book *copy[MOST];
    step_count = 0;
    for (int i = 0; i < row_count; i++) copy[i] = row[i];
    int ok = sort_books(keep ? row : copy, row_count, (enum Sort)how, (enum Key)key);
    return ok ? step_count : 0;
}
int OUT(search)(int how, int id) { step_count = 0; return how ? find_binary(row, row_count, id) : find_linear(row, row_count, id); }
int OUT(climb)(int id) { step_count = 0; return tree_find(id) != 0; }
int OUT(walk_books)(int order) { step_count = 0; tree_walk(tree, (enum Order)order, -1); return step_count; }
int OUT(walk_genres)(int wide, int from) { step_count = 0; if (wide) walk_wide(from); else walk_deep(from); return step_count; }
int OUT(look_up)(void) { step_count = 0; const Book *b = title_find(words[0]); return b ? b->id : -1; }
int OUT(drawer)(void) { return drawer_of(words[0]); }

void OUT(view)(int id) { pile_push(&viewed, id); }
int  OUT(unview)(void) { return pile_pop(&viewed); }
int  OUT(pile)(int i) { return i < viewed.count ? viewed.ids[i] : -1; }
int  OUT(join)(int member) { return queue_join(&waiting, member); }
int  OUT(serve)(void) { return queue_serve(&waiting); }
int  OUT(in_line)(int i) { return i < waiting.count ? waiting.members[(waiting.front + i) % QUEUE_MAX] : -1; }
int  OUT(add_up)(void) { int a = 0; step_count = 0; return postfix(words[0], &a) ? a : (int)0x80000000; }
void OUT(turn_round)(void) { step_count = 0; reverse_text(words[0], words[1]); }
