#include "library.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>

static void quiet(int step, int a, int b) { (void)step; (void)a; (void)b; }
void (*on_step)(int step, int a, int b) = quiet;

/* ---------- 1. Array ---------- */

const char *const genres[GENRES] = {
    "Fiction", "Non-Fiction", "Science", "Technology", "History",
    "Biography", "Mystery", "Romance", "Fantasy", "Self-Help"
};

int genre_number(const char *name) {
    for (int i = 0; i < GENRES; i++)
        if (strcmp(genres[i], name) == 0) return i;
    return -1;
}

/* ---------- 2. Singly linked list ---------- */

Node *shelf = NULL;
static int count = 0;

/* ---------- 3. Doubly linked list ---------- */

Link *browse_start = NULL;

/* ---------- 4. Stack ---------- */

Pile viewed;

void pile_push(Pile *p, int id) {
    if (p->count == PILE_MAX) {
        memmove(p->ids, p->ids + 1, (PILE_MAX - 1) * sizeof(int));
        p->count--;
    }
    p->ids[p->count++] = id;
    on_step(PUSH, id, 0);
}

int pile_pop(Pile *p) {
    if (p->count == 0) return NO_BOOK;
    int id = p->ids[--p->count];
    on_step(POP, id, 0);
    return id;
}

/* Last in, first out turns any text around. `out` needs as much room as `text`. */
void reverse_text(const char *text, char *out) {
    int n = (int)strlen(text), at = 0;
    for (int i = 0; i < n; i++) on_step(PUSH, (unsigned char)text[i], 1);
    for (int top = n - 1; top >= 0; top--) {
        on_step(POP, (unsigned char)text[top], 1);
        out[at++] = text[top];
    }
    out[at] = '\0';
}

/* "3 4 + 2 *" is (3 + 4) * 2. Numbers can have several digits. */
int postfix(const char *sum, int *answer) {
    int stack[64], top = 0;
    for (int i = 0; sum[i]; i++) {
        char c = sum[i];
        if (c == ' ') continue;
        if (c >= '0' && c <= '9') {
            long long n = 0;
            while (sum[i] >= '0' && sum[i] <= '9') {
                n = n * 10 + (sum[i++] - '0');
                if (n > INT_MAX) return 0;
            }
            i--;
            if (top == 64) return 0;
            stack[top++] = (int)n;
            on_step(PUSH, (int)n, 0);
            continue;
        }
        if (top < 2) return 0;
        long long b = stack[--top], a = stack[--top], r;
        on_step(POP, (int)b, 0);
        on_step(POP, (int)a, 0);
        if      (c == '+') r = a + b;
        else if (c == '-') r = a - b;
        else if (c == '*') r = a * b;
        else if (c == '/' && b != 0) r = a / b;
        else return 0;
        if (r > INT_MAX || r < INT_MIN) return 0;
        stack[top++] = (int)r;
        on_step(PUSH, (int)r, 0);
    }
    if (top != 1) return 0;
    *answer = stack[0];
    return 1;
}

/* ---------- 5. Circular queue ---------- */

Queue waiting;

int queue_join(Queue *q, int member) {
    if (q->count == QUEUE_MAX) return 0;
    q->members[(q->front + q->count++) % QUEUE_MAX] = member;
    return 1;
}

int queue_serve(Queue *q) {
    if (q->count == 0) return NO_BOOK;
    int member = q->members[q->front];
    q->front = (q->front + 1) % QUEUE_MAX;
    q->count--;
    return member;
}

/* ---------- 6. Binary search tree ---------- */

Leaf *tree = NULL;

Book *tree_find(int id) {
    const Leaf *at = tree;
    while (at) {
        on_step(VISIT, at->book->id, 0);
        if (at->book->id == id) return at->book;
        at = id < at->book->id ? at->left : at->right;
    }
    return NULL;
}

static void tree_take(int id) {
    Leaf **at = &tree;
    while (*at && (*at)->book->id != id) at = id < (*at)->book->id ? &(*at)->left : &(*at)->right;
    Leaf *gone = *at;
    if (!gone) return;
    if (gone->left && gone->right) {
        /* The next bigger book takes its place. */
        Leaf **next = &gone->right;
        while ((*next)->left) next = &(*next)->left;
        Leaf *up = *next;
        gone->book = up->book;
        *next = up->right;
        free(up);
    } else {
        *at = gone->left ? gone->left : gone->right;
        free(gone);
    }
}

void tree_walk(const Leaf *leaf, enum Order order, int from) {
    if (!leaf) return;
    int id = leaf->book->id;
    if (order == PRE_ORDER) on_step(VISIT, id, from);
    tree_walk(leaf->left, order, id);
    if (order == IN_ORDER) on_step(VISIT, id, from);
    tree_walk(leaf->right, order, id);
    if (order == POST_ORDER) on_step(VISIT, id, from);
}

/* ---------- 7. Hash table ---------- */

Card *drawers[DRAWERS];

int drawer_of(const char *title) {
    unsigned h = 0;
    for (int i = 0; title[i]; i++) h = (h * 31 + (unsigned char)title[i]) % DRAWERS;
    return (int)h;
}

Book *title_find(const char *title) {
    int d = drawer_of(title);
    on_step(DRAWER, d, 0);
    for (const Card *c = drawers[d]; c; c = c->next) {
        on_step(CARD, c->book->id, 0);
        if (strcmp(c->book->title, title) == 0) return c->book;
    }
    return NULL;
}

/* ---------- Adding and removing ---------- */

int library_count(void) { return count; }

int library_add(Book b) {
    if (b.id < 1 || !b.title[0] || b.genre < 0 || b.genre >= GENRES) return 0;
    Leaf **place = &tree;
    while (*place) {
        if ((*place)->book->id == b.id) return 0;
        place = b.id < (*place)->book->id ? &(*place)->left : &(*place)->right;
    }
    Book *book = malloc(sizeof *book);
    Node *node = malloc(sizeof *node);
    Link *link = malloc(sizeof *link);
    Leaf *leaf = malloc(sizeof *leaf);
    Card *card = malloc(sizeof *card);
    if (!book || !node || !link || !leaf || !card) {
        free(book); free(node); free(link); free(leaf); free(card);
        return 0;
    }
    *book = b;
    *node = (Node){book, shelf};
    shelf = node;
    *link = (Link){book, NULL, browse_start};
    if (browse_start) browse_start->before = link;
    browse_start = link;
    *leaf = (Leaf){book, NULL, NULL};
    *place = leaf;
    int d = drawer_of(book->title);
    *card = (Card){book, drawers[d]};
    drawers[d] = card;
    count++;
    return 1;
}

int library_remove(int id) {
    Node **n = &shelf;
    while (*n && (*n)->book->id != id) n = &(*n)->next;
    if (!*n) return 0;
    Node *node = *n;
    Book *book = node->book;
    *n = node->next;
    free(node);

    Link *l = browse_start;
    while (l->book != book) l = l->after;
    if (l->before) l->before->after = l->after; else browse_start = l->after;
    if (l->after) l->after->before = l->before;
    free(l);

    tree_take(id);

    Card **c = &drawers[drawer_of(book->title)];
    while ((*c)->book != book) c = &(*c)->next;
    Card *card = *c;
    *c = card->next;
    free(card);

    int kept = 0;
    for (int i = 0; i < viewed.count; i++)
        if (viewed.ids[i] != id) viewed.ids[kept++] = viewed.ids[i];
    viewed.count = kept;

    free(book);
    count--;
    return 1;
}

void library_clear(void) {
    while (shelf) library_remove(shelf->book->id);
    waiting = (Queue){0};
}

/* ---------- 8. Graph ---------- */

const int doors[][2] = {{0, 6}, {0, 8}, {6, 7}, {2, 3}, {4, 5}, {1, 4}, {1, 9}, {9, 5}, {1, 2}};
const int door_count = sizeof doors / sizeof *doors;

static int joined(int a, int b) {
    for (int i = 0; i < door_count; i++)
        if ((doors[i][0] == a && doors[i][1] == b) || (doors[i][0] == b && doors[i][1] == a)) return 1;
    return 0;
}

static void deeper(int at, int from, int *seen) {
    seen[at] = 1;
    on_step(VISIT, at, from);
    for (int i = 0; i < GENRES; i++)
        if (joined(at, i) && !seen[i]) deeper(i, at, seen);
}

void walk_deep(int from) {
    int seen[GENRES] = {0};
    if (from >= 0 && from < GENRES) deeper(from, -1, seen);
}

void walk_wide(int from) {
    int line[GENRES], came[GENRES], seen[GENRES] = {0}, front = 0, end = 0;
    if (from < 0 || from >= GENRES) return;
    line[end] = from; came[end++] = -1; seen[from] = 1;
    while (front < end) {
        int at = line[front];
        on_step(VISIT, at, came[front++]);
        for (int i = 0; i < GENRES; i++)
            if (joined(at, i) && !seen[i]) { seen[i] = 1; line[end] = i; came[end++] = at; }
    }
}

/* ---------- Sorting ---------- */

static enum Key sort_key;

static int order(const Book *a, const Book *b) {
    if (sort_key == BY_TITLE) { int c = strcmp(a->title, b->title); if (c) return c; }
    if (sort_key == BY_PRICE && a->price != b->price) return a->price < b->price ? -1 : 1;
    return (a->id > b->id) - (a->id < b->id);
}
static int compare(Book **b, int i, int j) { on_step(COMPARE, i, j); return order(b[i], b[j]); }
static void swap(Book **b, int i, int j) {
    if (i == j) return;
    Book *t = b[i]; b[i] = b[j]; b[j] = t;
    on_step(SWAP, i, j);
}
static void put(Book **b, int i, Book *book) { b[i] = book; on_step(PUT, i, book->id); }

static void bubble(Book **b, int n) {
    for (int end = n - 1, moved = 1; moved && end > 0; end--) {
        moved = 0;
        for (int i = 0; i < end; i++)
            if (compare(b, i, i + 1) > 0) { swap(b, i, i + 1); moved = 1; }
    }
}

static void selection(Book **b, int n) {
    for (int i = 0; i < n - 1; i++) {
        int least = i;
        for (int j = i + 1; j < n; j++) if (compare(b, j, least) < 0) least = j;
        swap(b, i, least);
    }
}

static void insertion(Book **b, int n) {
    for (int i = 1; i < n; i++)
        for (int j = i; j > 0 && compare(b, j, j - 1) < 0; j--) swap(b, j, j - 1);
}

static void quick(Book **b, int low, int high) {
    if (low >= high) return;
    swap(b, low + (high - low) / 2, high);   /* the middle book, so a sorted shelf isn't slow */
    int edge = low;
    for (int i = low; i < high; i++)
        if (compare(b, i, high) < 0) swap(b, i, edge++);
    swap(b, edge, high);
    quick(b, low, edge - 1);
    quick(b, edge + 1, high);
}

static void merge(Book **b, Book **spare, int low, int high) {
    if (low >= high) return;
    int middle = low + (high - low) / 2, i = low, j = middle + 1, k = low;
    merge(b, spare, low, middle);
    merge(b, spare, middle + 1, high);
    while (i <= middle && j <= high) { int first = compare(b, i, j) <= 0 ? i++ : j++; spare[k++] = b[first]; }
    while (i <= middle) spare[k++] = b[i++];
    while (j <= high) spare[k++] = b[j++];
    for (k = low; k <= high; k++) put(b, k, spare[k]);
}

static void sink(Book **b, int n, int i) {
    for (;;) {
        int big = i, l = 2 * i + 1, r = l + 1;
        if (l < n && compare(b, l, big) > 0) big = l;
        if (r < n && compare(b, r, big) > 0) big = r;
        if (big == i) return;
        swap(b, i, big);
        i = big;
    }
}

static void heap(Book **b, int n) {
    for (int i = n / 2 - 1; i >= 0; i--) sink(b, n, i);
    for (int i = n - 1; i > 0; i--) { swap(b, 0, i); sink(b, i, 0); }
}

int sort_books(Book **books, int n, enum Sort sort, enum Key key) {
    sort_key = key;
    if (sort == BUBBLE) bubble(books, n);
    else if (sort == SELECTION) selection(books, n);
    else if (sort == INSERTION) insertion(books, n);
    else if (sort == QUICK) quick(books, 0, n - 1);
    else if (sort == HEAP) heap(books, n);
    else if (sort == MERGE) {
        if (n < 2) return 1;
        Book **spare = malloc((size_t)n * sizeof *spare);
        if (!spare) return 0;
        merge(books, spare, 0, n - 1);
        free(spare);
    } else return 0;
    return 1;
}

/* ---------- Searching ---------- */

int find_linear(Book **books, int n, int id) {
    for (int i = 0; i < n; i++) {
        on_step(LOOK, i, 0);
        if (books[i]->id == id) return i;
    }
    return -1;
}

int find_binary(Book **books, int n, int id) {
    int low = 0, high = n - 1;
    while (low <= high) {
        int middle = low + (high - low) / 2;
        on_step(LOOK, middle, 0);
        if (books[middle]->id == id) return middle;
        if (books[middle]->id < id) low = middle + 1; else high = middle - 1;
    }
    return -1;
}

/* ---------- Sample books. The prices are made up. ---------- */

void load_samples(void) {
    static const Book samples[] = {
        {112, "Dune", "Frank Herbert", 450, 0, 1},
        {106, "A Brief History of Time", "Stephen Hawking", 399, 2, 1},
        {118, "Gone Girl", "Gillian Flynn", 375, 6, 1},
        {103, "Sapiens", "Yuval Noah Harari", 499, 4, 1},
        {109, "The Hobbit", "J.R.R. Tolkien", 425, 8, 1},
        {115, "Wings of Fire", "A.P.J. Abdul Kalam", 275, 5, 1},
        {121, "The Pragmatic Programmer", "Hunt and Thomas", 799, 3, 1},
        {101, "The Great Gatsby", "F. Scott Fitzgerald", 299, 0, 1},
        {104, "Murder on the Orient Express", "Agatha Christie", 349, 6, 0},
        {107, "Atomic Habits", "James Clear", 379, 9, 1},
        {110, "Pride and Prejudice", "Jane Austen", 199, 7, 1},
        {113, "Cosmos", "Carl Sagan", 525, 2, 1},
        {116, "The Discovery of India", "Jawaharlal Nehru", 599, 4, 1},
        {119, "Educated", "Tara Westover", 410, 5, 1},
        {123, "Deep Work", "Cal Newport", 360, 9, 1},
        {102, "Clean Code", "Robert C. Martin", 649, 3, 1},
        {105, "Harry Potter and the Sorcerer's Stone", "J.K. Rowling", 395, 8, 1},
        {108, "The God of Small Things", "Arundhati Roy", 350, 0, 1},
        {111, "Freakonomics", "Levitt and Dubner", 340, 1, 1},
        {114, "The Guide", "R.K. Narayan", 225, 0, 1},
        {117, "Outliers", "Malcolm Gladwell", 385, 1, 1},
        {120, "Jane Eyre", "Charlotte Bronte", 210, 7, 1},
        {122, "The C Programming Language", "Kernighan and Ritchie", 699, 3, 1},
        {124, "The Hound of the Baskervilles", "Arthur Conan Doyle", 180, 6, 1},
    };
    for (int i = 0; i < (int)(sizeof samples / sizeof *samples); i++) library_add(samples[i]);
}
