/* gcc -Wall -Wextra -fsanitize=address,undefined -Isrc -o test tests/test.c src/library.c && ./test */
#include "library.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int seen[256], steps;
static void watch(int step, int a, int b) { (void)b; if (step == VISIT && steps < 256) seen[steps++] = a; }

static int leaves(const Leaf *l, int low, int high) {
    if (!l) return 0;
    assert(l->book->id > low && l->book->id < high);
    return 1 + leaves(l->left, low, l->book->id) + leaves(l->right, l->book->id, high);
}

/* Every structure holds the same books. */
static void same(void) {
    int list = 0, both = 0, cards = 0;
    for (Node *n = shelf; n; n = n->next) { list++; assert(tree_find(n->book->id) == n->book && title_find(n->book->title)); }
    for (Link *l = browse_start, *p = NULL; l; p = l, l = l->after) { both++; assert(l->before == p); }
    for (int i = 0; i < DRAWERS; i++) for (Card *c = drawers[i]; c; c = c->next) cards++;
    assert(list == library_count() && both == list && cards == list && leaves(tree, 0, 1 << 30) == list);
}

int main(void) {
    load_samples();
    assert(library_count() == 24);
    same();

    Book extra = {500, "Test", "Nobody", 10, 0, 1}, twin = {102, "Twin", "Nobody", 10, 0, 1}, wrong = {501, "Test", "Nobody", 10, 99, 1};
    assert(library_add(extra) && !library_add(extra) && !library_add(twin) && !library_add(wrong));
    pile_push(&viewed, 500); pile_push(&viewed, 101);
    assert(library_remove(500) && !library_remove(500) && !title_find("Test") && !tree_find(500));
    assert(viewed.count == 1 && viewed.ids[0] == 101);

    /* All six sorts agree, for every key, on many mixed shelves. */
    srand(1);
    for (int round = 0; round < 300; round++) {
        Book *books[24], *mixed[24];
        int n = 0;
        for (Node *p = shelf; p; p = p->next) books[n++] = p->book;
        for (int i = n - 1; i > 0; i--) { int j = rand() % (i + 1); Book *t = books[i]; books[i] = books[j]; books[j] = t; }
        int use = round % (n + 1);
        for (int key = BY_ID; key <= BY_PRICE; key++) {
            Book *first[24];
            for (int s = 0; s < SORTS; s++) {
                memcpy(mixed, books, sizeof mixed);
                assert(sort_books(mixed, use, s, key));
                if (s == 0) memcpy(first, mixed, sizeof first);
                assert(!memcmp(first, mixed, (size_t)use * sizeof *mixed));
                for (int i = 1; i < use; i++) {
                    if (key == BY_ID) assert(mixed[i - 1]->id < mixed[i]->id);
                    if (key == BY_TITLE) assert(strcmp(mixed[i - 1]->title, mixed[i]->title) < 0);
                    if (key == BY_PRICE) assert(mixed[i - 1]->price <= mixed[i]->price);
                }
            }
        }
        sort_books(books, n, MERGE, BY_ID);
        for (int i = 0; i < n; i++) assert(find_binary(books, n, books[i]->id) == i && find_linear(books, n, books[i]->id) == i);
        assert(find_binary(books, n, 1) == -1 && find_binary(books, n, 999) == -1 && find_linear(books, n, 999) == -1);
    }

    on_step = watch;
    steps = 0; tree_walk(tree, IN_ORDER, -1);
    for (int i = 0; i < 24; i++) assert(seen[i] == 101 + i);
    for (int g = 0; g < GENRES; g++) {
        steps = 0; walk_deep(g); int deep = steps;
        steps = 0; walk_wide(g);
        assert(deep == steps && seen[0] == g);
    }

    int answer;
    char out[32];
    assert(postfix("3 4 + 2 *", &answer) && answer == 14);
    assert(postfix("12 4 /", &answer) && answer == 3);
    assert(!postfix("", &answer) && !postfix("+", &answer) && !postfix("1 2", &answer) && !postfix("1 0 /", &answer));
    assert(!postfix("99999999999", &answer) && !postfix("2147483647 1 +", &answer) && !postfix("1 2 x", &answer));
    reverse_text("library", out);
    assert(!strcmp(out, "yrarbil"));

    for (int turn = 0; turn < 3; turn++) {
        for (int i = 0; i < QUEUE_MAX; i++) assert(queue_join(&waiting, i));
        assert(!queue_join(&waiting, 99));
        for (int i = 0; i < QUEUE_MAX; i++) assert(queue_serve(&waiting) == i);
        assert(queue_serve(&waiting) == NO_BOOK);
        queue_join(&waiting, 7); queue_serve(&waiting);
    }
    for (int i = 0; i < 50; i++) pile_push(&viewed, i);
    assert(viewed.count == PILE_MAX && pile_pop(&viewed) == 49 && viewed.ids[0] == 30);

    /* Take books out in a mixed order. */
    int ids[24];
    for (int i = 0; i < 24; i++) ids[i] = 101 + i * 7 % 24;
    for (int i = 0; i < 24; i++) { assert(library_remove(ids[i])); same(); }
    assert(!shelf && !tree && !browse_start && library_count() == 0);
    puts("All tests passed");
}
