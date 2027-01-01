/* The library in your terminal. Type `help` for the commands. */
#include "library.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#endif

#define FILE_NAME "books.tsv"
#define BOLD  "\033[1m"
#define PLAIN "\033[0m"
static const int paint[GENRES] = {203, 109, 74, 29, 173, 222, 61, 211, 141, 150};
static long looks, moves;

static void tally(int step, int a, int b) {
    (void)a; (void)b;
    if (step == COMPARE || step == LOOK || step == CARD) looks++;
    if (step == SWAP || step == PUT) moves++;
}
static void say_visit(int step, int a, int b) { (void)b; if (step == VISIT) printf("  %d", a); }
static void say_room(int step, int a, int b) { (void)b; if (step == VISIT) printf("  %s\n", genres[a]); }
static void say_stack(int step, int a, int b) {
    if (step == PUSH) printf(b ? "  push %c\n" : "  push %d\n", a);
    if (step == POP) printf(b ? "  pop  %c\n" : "  pop  %d\n", a);
}

static int read_line(const char *ask, char *out, int size) {
    fputs(ask, stdout);
    fflush(stdout);
    if (!fgets(out, size, stdin)) return 0;
    size_t n = strcspn(out, "\r\n");
    if (!out[n]) for (int c; (c = getchar()) != '\n' && c != EOF;) {}
    out[n] = '\0';
    for (char *p = out; *p; p++) if ((unsigned char)*p < ' ') *p = ' ';   /* no tabs in the saved file */
    return 1;
}
static int number(const char *text, int *n) {
    char *end;
    long v = strtol(text, &end, 10);
    while (*end == ' ') end++;
    if (end == text || *end || v < 1 || v > 999999) return 0;
    *n = (int)v;
    return 1;
}
static Book **as_array(int *n) {
    Book **books = malloc((size_t)(library_count() + 1) * sizeof *books);
    *n = 0;
    if (books) for (Node *p = shelf; p; p = p->next) books[(*n)++] = p->book;
    return books;
}

/* Spines standing on a shelf, with the title written downwards. */
static void draw(Book **books, int n) {
    for (int start = 0; start < n; start += 19) {
        int end = start + 19 < n ? start + 19 : n;
        for (int row = 0; row < 15; row++) {
            fputs("  ", stdout);
            for (int i = start; i < end; i++) {
                int length = (int)strlen(books[i]->title), tall = 9 + length % 6, at = row - (15 - tall);
                if (at < 0) { fputs("    ", stdout); continue; }
                unsigned char c = at > 0 && at <= length && at < tall - 1 ? (unsigned char)books[i]->title[at - 1] : ' ';
                printf("\033[48;5;%d;38;5;16m %c \033[0m ", books[i]->available ? paint[books[i]->genre] : 240, c < 128 ? c : ' ');
            }
            putchar('\n');
        }
        fputs("  ", stdout);
        for (int i = start; i < end; i++) printf("\033[48;5;94;38;5;230m%-4d" PLAIN, books[i]->id);
        puts("\n");
    }
}
static void show(const Book *b) {
    printf("\n  " BOLD "%s" PLAIN "\n  %s. %s, Rs %.2f. Number %d, %s.\n", b->title, b->author, genres[b->genre], b->price, b->id,
           b->available ? "on the shelf" : "borrowed");
}

static void save(void) {
    int n;
    Book **books = as_array(&n);
    FILE *f = books ? fopen(FILE_NAME, "w") : NULL;
    if (!f) { puts("  The books could not be saved."); free(books); return; }
    for (int i = n - 1; i >= 0; i--)
        fprintf(f, "%d\t%s\t%s\t%.2f\t%d\t%d\n", books[i]->id, books[i]->title, books[i]->author, books[i]->price, books[i]->genre, books[i]->available);
    if (fclose(f)) puts("  The books could not be saved.");
    free(books);
}
static int load(void) {
    FILE *f = fopen(FILE_NAME, "r");
    char line[512];
    if (!f) return 0;
    while (fgets(line, sizeof line, f)) {
        Book b = {0};
        if (sscanf(line, "%d\t%99[^\t]\t%79[^\t]\t%f\t%d\t%d", &b.id, b.title, b.author, &b.price, &b.genre, &b.available) == 6) library_add(b);
    }
    fclose(f);
    return 1;
}

static void add(void) {
    Book b = {.available = 1};
    char text[32];
    if (!read_line("  Number: ", text, sizeof text)) return;
    if (!number(text, &b.id)) { puts("  Use a whole number from 1."); return; }
    if (!read_line("  Title: ", b.title, sizeof b.title) || !read_line("  Author: ", b.author, sizeof b.author)) return;
    if (!b.author[0]) strcpy(b.author, "Unknown");
    for (int i = 0; i < GENRES; i++) printf("  %d %s%s", i + 1, genres[i], i % 5 == 4 ? "\n" : "");
    if (!read_line("  Genre number: ", text, sizeof text) || !number(text, &b.genre)) b.genre = 0;
    b.genre--;
    if (!read_line("  Price: ", text, sizeof text)) return;
    b.price = strtof(text, NULL);
    if (!(b.price >= 0 && b.price < 1000000)) b.price = 0;
    puts(library_add(b) ? "  It is on the shelf." : "  Not added. The number may be taken, or the title or genre is missing.");
}
static void browse(void) {
    char text[8];
    for (Link *at = browse_start; at;) {
        show(at->book);
        if (!read_line("  n next, b back, Enter to stop: ", text, sizeof text)) return;
        if (text[0] == 'n') { if (at->after) at = at->after; else puts("  That was the last book."); }
        else if (text[0] == 'b') { if (at->before) at = at->before; else puts("  This is the first book."); }
        else return;
    }
}
static const char *const sort_names[SORTS] = {"bubble", "selection", "insertion", "quick", "merge", "heap"};
static void sort(const char *rest) {
    char name[16] = "", by[16] = "";
    sscanf(rest, "%15s %15s", name, by);
    enum Key key = !strcmp(by, "title") ? BY_TITLE : !strcmp(by, "price") ? BY_PRICE : BY_ID;
    int n, known = 0;
    for (int s = 0; s < SORTS; s++) {
        if (strcmp(name, "race") && strcmp(name, sort_names[s])) continue;
        known = 1;
        Book **books = as_array(&n);
        if (!books) return;
        looks = moves = 0;
        on_step = tally;
        int done = sort_books(books, n, s, key);
        if (done && strcmp(name, "race")) draw(books, n);
        if (done) printf("  %-10s %5ld comparisons %5ld moves\n", sort_names[s], looks, moves);
        free(books);
    }
    if (!known) puts("  Try: sort quick, sort heap title, sort race");
}
static void find(const char *rest) {
    int id, n;
    if (!number(rest, &id)) { puts("  Try: find 105"); return; }
    Book **books = as_array(&n);
    if (!books) return;
    on_step = tally;
    looks = 0; find_linear(books, n, id); printf("  One by one    %3ld looks\n", looks);
    sort_books(books, n, MERGE, BY_ID);
    looks = 0; find_binary(books, n, id); printf("  Halving       %3ld looks\n", looks);
    fputs("  Down the tree", stdout);
    on_step = say_visit;
    Book *b = tree_find(id);
    putchar('\n');
    free(books);
    if (b) { show(b); pile_push(&viewed, id); } else puts("  No book has that number.");
}
static void walk_tree(void) {
    static const char *const names[] = {"In order  ", "Root first", "Root last "};
    on_step = say_visit;
    for (int o = IN_ORDER; o <= POST_ORDER; o++) { printf("  " BOLD "%s" PLAIN, names[o]); tree_walk(tree, o, -1); putchar('\n'); }
}

static void help(void) {
    puts("\n  " BOLD "Books" PLAIN "     shelf, browse, add, remove 105, borrow 105, return 105"
         "\n  " BOLD "Finding" PLAIN "   find 105, title Clean Code, viewed"
         "\n  " BOLD "Sorting" PLAIN "   sort quick, sort heap title, sort merge price, sort race"
         "\n  " BOLD "Walking" PLAIN "   tree, genres, genres 7"
         "\n  " BOLD "Waiting" PLAIN "   wait 12, serve, queue"
         "\n  " BOLD "Stack" PLAIN "     sum 3 4 + 2 *, reverse library"
         "\n  " BOLD "Leave" PLAIN "     quit (your books are saved in " FILE_NAME ")\n");
}

int main(void) {
#ifdef _WIN32
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode;
    SetConsoleOutputCP(CP_UTF8);
    if (GetConsoleMode(out, &mode)) SetConsoleMode(out, mode | 0x0004);   /* colours */
#endif
    if (!load()) load_samples();
    int n;
    Book **books = as_array(&n);
    if (books) draw(books, n);
    free(books);
    help();
    char line[256];
    while (read_line("library> ", line, sizeof line)) {
        char word[16] = "";
        int used = 0, id;
        sscanf(line, " %15s %n", word, &used);
        const char *rest = used ? line + used : "";
        on_step = tally;
        if (!word[0]) continue;
        if (!strcmp(word, "quit") || !strcmp(word, "exit")) break;
        if (!strcmp(word, "help")) help();
        else if (!strcmp(word, "shelf")) { books = as_array(&n); if (books) draw(books, n); free(books); if (!n) puts("  The shelf is empty."); }
        else if (!strcmp(word, "browse")) browse();
        else if (!strcmp(word, "add")) add();
        else if (!strcmp(word, "remove")) puts(number(rest, &id) && library_remove(id) ? "  Removed." : "  No book has that number.");
        else if (!strcmp(word, "borrow") || !strcmp(word, "return")) {
            Book *b = number(rest, &id) ? tree_find(id) : NULL;
            int back = word[0] == 'r';
            if (!b) puts("  No book has that number.");
            else if (b->available == back) puts(back ? "  That book is already on the shelf." : "  Someone has that book. Type: wait and your member number.");
            else { b->available = back; puts(back ? "  Back on the shelf." : "  It is yours."); }
        }
        else if (!strcmp(word, "find")) find(rest);
        else if (!strcmp(word, "title")) {
            looks = 0;
            Book *b = title_find(rest);
            printf("  Drawer %d, %ld %s read.\n", drawer_of(rest), looks, looks == 1 ? "card" : "cards");
            if (b) { show(b); pile_push(&viewed, b->id); } else puts("  No card has exactly that title.");
        }
        else if (!strcmp(word, "viewed")) { for (int i = viewed.count - 1; i >= 0; i--) { Book *b = tree_find(viewed.ids[i]); printf("  %d  %s\n", viewed.ids[i], b ? b->title : ""); } if (!viewed.count) puts("  You haven't looked at a book yet."); }
        else if (!strcmp(word, "sort")) sort(rest);
        else if (!strcmp(word, "tree")) walk_tree();
        else if (!strcmp(word, "genres")) {
            if (number(rest, &id) && id <= GENRES) { on_step = say_room; puts("  " BOLD "Depth first" PLAIN); walk_deep(id - 1); puts("  " BOLD "Breadth first" PLAIN); walk_wide(id - 1); }
            else for (int i = 0; i < GENRES; i++) printf("  %2d  \033[48;5;%dm  " PLAIN " %s\n", i + 1, paint[i], genres[i]);
        }
        else if (!strcmp(word, "wait")) puts(!number(rest, &id) ? "  Try: wait 12" : queue_join(&waiting, id) ? "  You are in the queue." : "  The queue is full.");
        else if (!strcmp(word, "serve")) { int m = queue_serve(&waiting); if (m == NO_BOOK) puts("  Nobody is waiting."); else printf("  Member %d is next.\n", m); }
        else if (!strcmp(word, "queue")) { for (int i = 0; i < waiting.count; i++) printf("  %d", waiting.members[(waiting.front + i) % QUEUE_MAX]); puts(waiting.count ? "" : "  Nobody is waiting."); }
        else if (!strcmp(word, "sum")) { int a; on_step = say_stack; if (postfix(rest, &a)) printf("  The answer is %d\n", a); else puts("  That sum doesn't work. Try: sum 3 4 + 2 *"); }
        else if (!strcmp(word, "reverse")) { char out[256]; reverse_text(rest, out); printf("  %s\n", out); }
        else puts("  I don't know that one. Type help.");
    }
    save();
    library_clear();
    puts("  Goodbye.");
}
