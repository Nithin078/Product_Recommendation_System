# Product Recommendation System (C + DSA)

Interactive CLI that stores **users** and **products**, records **search/buy** behavior, and recommends items with a **hybrid engine** built from classic data structures and algorithms.

## Features

- Add and list users and products
- Record product **searches** and **purchases**
- Build a **product co-occurrence graph** from interaction history
- Hybrid recommendations:
  1. **Graph** — products frequently co-searched / co-bought
  2. **Collaborative filtering** — Jaccard similarity over purchase sets
  3. **Category affinity** — same category as items the user already engaged with
- Rank top-K results with a **binary max-heap**
- Built-in **demo dataset** for a quick walkthrough

## DSA Map

| Structure | Implementation | Used for |
|-----------|----------------|----------|
| Hash table (chaining) | `hash_table.c` | O(1) avg user/product lookup by ID |
| Singly linked list | `list.c` | Search/purchase history; set ops for Jaccard |
| Weighted graph (adjacency lists) | `graph.c` | Product co-occurrence edges |
| Binary max-heap | `heap.c` | Top-K recommendation ranking |
| Jaccard similarity | `list_jaccard` | User–user collaborative filtering |

No external recommendation libraries — structures are hand-written in C.

## Project layout

```
include/          Public headers
src/
  common.c        I/O helpers, string utils
  list.c          Int linked list
  hash_table.c    Integer-key hash map
  graph.c         Undirected weighted graph
  heap.c          Max-heap of (product_id, score)
  product.c       Product model
  user.c          User model + histories
  store.c         Catalog + search/buy + demo seed
  recommender.c   Hybrid scoring + top-K
  cli.c           Interactive menu
  main.c          Entry point
Makefile
build.bat         Windows one-shot build
```

## Build

**Windows (MinGW / gcc):**

```bat
build.bat
```

or:

```bat
gcc -std=c11 -Wall -Wextra -Iinclude -o recommend.exe src/main.c src/common.c src/list.c src/hash_table.c src/graph.c src/heap.c src/product.c src/user.c src/store.c src/recommender.c src/cli.c -lm
```

**Unix / make:**

```bash
make
```

## Run

```bat
recommend.exe
```

```bash
./recommend
```

## Quick demo

1. Start the program
2. Choose **9** — Load Demo Data
3. Choose **4** — List Products (IDs 1–12)
4. Choose **8** — Get Recommendations
   - User ID: `1` (Alice bought Laptop + Mouse)
   - Expect **Monitor**, **Keyboard**, **USB-C Hub**, etc.
5. Choose **7** — View User History for the same user

### Demo narrative

| User | Behavior | What you should see |
|------|----------|---------------------|
| Alice (1) | Bought Laptop, Mouse; searched Monitor | Electronics co-buys (Keyboard, Monitor) from Bob’s pattern |
| Bob (2) | Full desk setup | Hub / accessories via graph + category |
| Eve (5) | Bought Hoodie; searched Jeans | Jeans ranks high (search + Clothing category) |

## CLI menu

```
1. Add User
2. Add Product
3. List Users
4. List Products
5. Search Product (record interest)
6. Buy Product
7. View User History
8. Get Recommendations
9. Load Demo Data
0. Exit
```

## How recommendations are scored

For each candidate product \(p\) (not already purchased by user \(U\)):

```
score(p) = α · graph_score(p)
         + β · collab_score(p)
         + γ · category_score(p)
```

Defaults (`include/common.h`):

- `α = 1.0` (graph)
- `β = 2.0` (collaborative)
- `γ = 0.5` (category)
- Search co-occurrence edge weight = `1.0`
- Buy co-occurrence edge weight = `3.0`

**Graph:** when a user searches or buys products together over time, undirected edge weights between those product IDs increase. Neighbors of the user’s history contribute `graph_score`.

**Collaborative:** for every other user \(V\),  
`sim = |purchases(U) ∩ purchases(V)| / |purchases(U) ∪ purchases(V)|` (Jaccard).  
Products bought by similar users boost `collab_score`.

**Category:** products whose category appears in \(U\)’s searches/purchases get `category_score`.

Candidates with positive score go into a **max-heap**; the top **K** are returned. Score breakdown is printed for each recommendation.

### Cold start

- New user with no history → popularity-style fallback from graph strength / catalog fill
- Sparse history → category + any existing graph neighbors still apply

## Complexity (typical)

| Operation | Cost |
|-----------|------|
| Add/get user or product | Avg O(1) hash |
| Search / buy | O(H) history + O(H) edge updates |
| Recommend | O(U · P_avg + E_u + C log C) — users × purchases for collab; neighbor scan for graph; heap over candidates |
| Space | O(U + P + E + histories) |

## Tunable constants

Edit `include/common.h`:

- `SEARCH_WEIGHT`, `BUY_WEIGHT`
- `ALPHA_GRAPH`, `BETA_COLLAB`, `GAMMA_CATEGORY`
- `DEFAULT_TOP_K`, `MAX_HISTORY`, `HASH_BUCKETS`

Rebuild after changes.

## Example session (scripted)

```
9          # load demo
8          # recommend
1          # Alice
5          # top 5
0          # exit
```

## License

Educational / project use.
