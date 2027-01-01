# Library Book Management System

A library program in C that puts a whole data structures course to work in one place: 8 data structures, 6 sorting algorithms and 3 ways to search.

## How it works

```mermaid
flowchart TD
    M[Main menu] --> B[Add or delete a book]
    M --> F[Search]
    M --> S[Sort]
    M --> W[Waitlist]
    M --> G[Genre suggestions]
    B --> L[(Linked list)]
    B --> T[(Binary search tree)]
    B --> H[(Hash table)]
    F -->|by ID| T
    F -->|by title| H
    S --> A[6 sorting algorithms]
    W --> Q[(Circular queue)]
    G --> R[(Graph: DFS and BFS)]
```

## Data structures

| Structure | What it does here |
| :-- | :-- |
| Array | Stores the genres |
| Singly linked list | The main list of books |
| Doubly linked list | Browse forwards and backwards |
| Stack | Recently viewed books, reversing text, postfix sums |
| Queue | Member waitlist |
| Binary search tree | Find a book by ID |
| Hash table | Find a book by title |
| Graph | Suggest related genres |

## Algorithms

| Algorithm | Average time |
| :-- | :-- |
| Bubble, selection and insertion sort | O(n²) |
| Quick, merge and heap sort | O(n log n) |
| Linear search | O(n) |
| Binary search | O(log n) |
| Hash search | O(1) |

## Libraries

Only the C standard library, so there is nothing to install.

## Start the project

You need a C compiler such as GCC. On Windows, install MinGW or use WSL.

```bash
git clone https://github.com/malharshah04/semester-4-miniproject-dsa.git
cd semester-4-miniproject-dsa
gcc -Wall -o library library_management.c
./library
```

On Windows, run `library.exe` in place of `./library`.

Seven sample books load when it starts. Type a menu number and press Enter. There is no database: books are kept in memory and cleared when you exit.

## Project structure

```
library_management.c            The whole program
DSA_Mini_Project_Report.docx    Project report
```

---

<p align="center">Made with love ❤️ by <a href="https://github.com/malharshah04">Malhar Shah</a></p>
