/* The library: 8 data structures, 6 sorts and 3 searches.
   It never prints. Every step is reported through `on_step`, so the same code
   drives the terminal program and the animated page. */
#ifndef LIBRARY_H
#define LIBRARY_H

#define GENRES     10
#define DRAWERS    53
#define PILE_MAX   20
#define QUEUE_MAX  20
#define NO_BOOK    (-1)

typedef struct {
    int   id;
    char  title[100];
    char  author[80];
    float price;
    int   genre;        /* place in genres[] */
    int   available;    /* 1 on the shelf, 0 borrowed */
} Book;

enum Step {
    LOOK,      /* a = place looked at                       */
    COMPARE,   /* a, b = the two places compared            */
    SWAP,      /* a, b = the two places swapped             */
    PUT,       /* a = place, b = id of the book put there   */
    VISIT,     /* a = id or genre, b = where it came from   */
    DRAWER,    /* a = drawer number                         */
    CARD,      /* a = id on the card looked at              */
    PUSH,      /* a = value                                 */
    POP        /* a = value                                 */
};
extern void (*on_step)(int step, int a, int b);

/* 1. Array */
extern const char *const genres[GENRES];
int genre_number(const char *name);

/* Every structure below is kept in step by these two. */
int  library_add(Book b);              /* 0 when the id is taken or wrong, or memory ran out */
int  library_remove(int id);
int  library_count(void);
void library_clear(void);

/* 2. Singly linked list, newest first */
typedef struct Node { Book *book; struct Node *next; } Node;
extern Node *shelf;

/* 3. Doubly linked list */
typedef struct Link { Book *book; struct Link *before, *after; } Link;
extern Link *browse_start;

/* 4. Stack */
typedef struct { int ids[PILE_MAX]; int count; } Pile;
extern Pile viewed;
void pile_push(Pile *p, int id);       /* the oldest falls out when it is full */
int  pile_pop(Pile *p);
void reverse_text(const char *text, char *out);
int  postfix(const char *sum, int *answer);   /* 0 when the sum is wrong */

/* 5. Circular queue */
typedef struct { int members[QUEUE_MAX]; int front, count; } Queue;
extern Queue waiting;
int  queue_join(Queue *q, int member);
int  queue_serve(Queue *q);

/* 6. Binary search tree, ordered by id */
typedef struct Leaf { Book *book; struct Leaf *left, *right; } Leaf;
extern Leaf *tree;
enum Order { IN_ORDER, PRE_ORDER, POST_ORDER };
Book *tree_find(int id);
void  tree_walk(const Leaf *leaf, enum Order order, int from);

/* 7. Hash table, chained */
typedef struct Card { Book *book; struct Card *next; } Card;
extern Card *drawers[DRAWERS];
int   drawer_of(const char *title);
Book *title_find(const char *title);

/* 8. Graph of related genres */
extern const int doors[][2];
extern const int door_count;
void walk_deep(int from);              /* depth first */
void walk_wide(int from);              /* breadth first */

/* Sorting and searching an array of books */
enum Sort { BUBBLE, SELECTION, INSERTION, QUICK, MERGE, HEAP, SORTS };
enum Key  { BY_ID, BY_TITLE, BY_PRICE };
int  sort_books(Book **books, int n, enum Sort sort, enum Key key);
int  find_linear(Book **books, int n, int id);
int  find_binary(Book **books, int n, int id);   /* the books must be sorted by id */

void load_samples(void);

#endif
