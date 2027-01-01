# Library Management in C

A library where every piece of furniture is a data structure. The shelf sorts itself, the card drawers are a hash table, the genres are rooms joined by doors. All of it is run by one C file, which works both in your terminal and, compiled to WebAssembly, in your browser.

8 data structures, 6 sorting algorithms and 3 ways to search.

## Two ways to use it

**In the browser**, you watch the C code work step by step:

- **Shelf.** Pick one of six sorts and watch the books move, or race all six. Find a book one by one or by halving.
- **Drawers.** Type a title and see which of the 53 drawers it leads to.
- **Tree.** Climb down to a number, or visit every book in three orders.
- **Desk.** A pile of books you just looked at, a queue of people, and a stack that works out sums.
- **Genres.** Walk through the rooms, going deep or going wide.

**In the terminal**, you run the library with short commands such as `find 105` and `sort heap title`. Your books are saved when you leave.

## How it works

```mermaid
flowchart TD
    L[library.c: all the data structures] -->|each step| M[main.c: terminal]
    L -->|each step| W[web.c, built as library.wasm]
    W --> P[app.js draws the step]
    M --> F[(books.tsv)]
```

The C code never draws anything. It reports each comparison, swap and visit, so what you see is what the code really did.

## Data structures

| Structure | What it does here |
| :-- | :-- |
| Array | The list of genres |
| Singly linked list | The books on the shelf |
| Doubly linked list | Browse forwards and backwards |
| Stack | Books you just looked at, sums, turning text round |
| Circular queue | Members waiting |
| Binary search tree | Find a book by number |
| Hash table with chaining | Find a book by title |
| Graph | Genres that are next to each other |

Adding or removing a book changes the lists, the tree and the hash table together.

## Algorithms

| Algorithm | Average time |
| :-- | :-- |
| Bubble, selection and insertion sort | O(n²) |
| Quick, merge and heap sort | O(n log n) |
| Linear search | O(n) |
| Binary search | O(log n) |
| Hash search | O(1) |
| Depth first and breadth first walks | O(V²) here |

## Libraries

Only the C standard library. The page uses no library either.

## Before you run it

- **The browser version needs no setup.** The compiled C code is already in `docs/`.
- **Want it live for free?** On GitHub open **Settings > Pages**, choose **Deploy from a branch**, then `main` and `/docs`, and save.

## Start the project

### In the terminal

You need a C compiler such as GCC. On Windows, install MinGW or use WSL.

```bash
git clone https://github.com/malharshah04/library-management-c.git
cd library-management-c
gcc -std=c11 -Wall -o library src/main.c src/library.c
./library
```

On Windows, run `library.exe`. Type `help` to see the commands.

### In the browser

The page is already built. From the project folder:

```bash
python -m http.server 8000 --directory docs
```

Then open http://localhost:8000. Opening `index.html` by double click doesn't work, because browsers block WebAssembly there.

To put it online, open the repository's **Settings**, then **Pages**, choose the branch `main` and the folder `/docs`, and save.

### What to put where

| To do this | Change this |
| :-- | :-- |
| Change the first books | `load_samples` in `src/library.c` |
| Join two genres with a door | `doors` in `src/library.c`, and the room's place in `PLAN` in `docs/app.js` |
| Change colours | `PAINT` in `docs/app.js` and the `:root` line in `docs/style.css` |
| Use your changed C code on the page | Run `./build-web.sh` (needs clang and lld) |

There are no keys and there is no database. The terminal program keeps your books in `books.tsv`, in the folder you run it from.

## Tests

```bash
gcc -std=c11 -Wall -Wextra -fsanitize=address,undefined -Isrc -o test tests/test.c src/library.c
./test
```

They check that all six sorts agree on 300 mixed shelves, that every structure holds the same books after each change, and that no memory is used wrongly.

## Project structure

```
src/library.c      The data structures and algorithms
src/main.c         The terminal program
src/web/           What joins the C code to the page
docs/              The page
tests/test.c       Tests
DSA_Mini_Project_Report.docx   Report on the first version
```

## Credits

**Designed and built by [Malhar Shah](https://github.com/malharshah04).**

The books are real, the prices are made up. Fonts: Caprasimo and Hanken Grotesk, under the SIL Open Font License.

---

<p align="center">Made with love ❤️ by <a href="https://github.com/malharshah04">Malhar Shah</a></p>
