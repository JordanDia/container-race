# Container Race

Micro-benchmarks comparing standard C++ containers on traversal, lookup, building and middle insertion. Big-O describes how work grows; these experiments measure the constant in front of it, which on a modern CPU is set mostly by memory access patterns: contiguous data that the prefetcher can stream versus nodes reached by chasing pointers.

## Setup

| | |
|---|---|
| CPU | Intel Core i9-12900KF (8 P-cores + 8 E-cores, 24 threads) |
| Caches | P-core: 48 KB L1d, 1.25 MB L2 per core. E-core: 32 KB L1d, 2 MB L2 per 4-core cluster. 30 MB shared L3 |
| OS | Windows 11 |
| Compiler | GCC 15.2 (MinGW-w64, UCRT), `-std=c++23 -O2 -Wall -Wextra` |
| Build | CMake + Ninja, Release |

### Build and run

```
cmake -S . -B build -G Ninja
cmake --build build
build/container_race e1 > results_e1.csv
build/container_race e2 > results_e2.csv
build/container_race e3 > results_e3.csv
build/container_race e4 > results_e4.csv
```

Each experiment is selected by its command-line argument. All results are combined in [`results.csv`](results.csv), one CSV line per measurement: `experiment,container,N,ns_per_op`.

## Method

- **Timer.** `Median_ns(f, runs = 7)` calls `f` once as a warm-up, then times 7 runs with `std::chrono::steady_clock` and returns the median. The median ignores one-off spikes from the OS better than the mean does.
- **Fixed inputs.** All random data comes from `std::mt19937` seeded with 42, so every run sees the same data.
- **Keeping the optimizer honest.** Every sum, lookup result and container size is added into a `sink` variable that is printed at the end of `main`, so `-O2` cannot remove the work. E2 also counts lookups that miss and reports them; there were none.
- **Repetitions.** E1 repeats each traversal `10,000,000 / N` times inside one timed run so small N still gives a measurable time, then divides by `N × reps`. At N = 10⁷ that is a single pass per run.
- **Fresh state per run.** In E3 and E4 the container is created inside the timed lambda, so each of the 8 calls builds from empty. This means the destructor is also timed, which matters for `list` and `map` (1M frees).
- **Shared random positions.** E4 generates all insert positions once per N before timing. The vector and the list perform exactly the same inserts, and the RNG is outside the timed loop.

### Limitations

- The benchmark is not pinned to a core. On a hybrid CPU the scheduler may place it on a P-core or an E-core, which have different cache sizes and clock speeds, and is a likely source of run-to-run variance.
- Each experiment was run on one machine, one compiler and one standard library (libstdc++). Node sizes and growth factors below are libstdc++ specifics.

## Results

### E1: sequential traversal (ns per element)

Sum every element. Only the loop is timed, not construction. Containers are built from `0..N-1` in order.

| N | vector | deque | list | list (fragmented) | set | unordered_set |
|---:|---:|---:|---:|---:|---:|---:|
| 10³ | 0.35 | 0.60 | 1.34 | 0.91 | 4.42 | 1.13 |
| 10⁴ | 0.34 | 0.60 | 2.18 | 6.20 | 4.44 | 2.39 |
| 10⁵ | 0.34 | 0.60 | 2.65 | 13.74 | 5.67 | 3.02 |
| 10⁶ | 0.35 | 0.61 | 3.65 | 39.90 | 9.82 | 4.20 |
| 10⁷ | 0.45 | 0.76 | 4.19 | 97.60 | 9.90 | 4.90 |

**E1b, fragmented list.** Built from a shuffled copy of the values, then `list::sort()`. `sort` relinks nodes without moving them, so traversing in sorted order visits nodes in effectively random memory order. At 10⁷ elements this is ~23× slower than the in-order list and ~220× slower than the vector.

### E2: random lookup, N = 10⁶ (ns per lookup)

10⁶ lookups of random existing keys, unique random keys in `[1, INT_MAX]`.

| container | ns/lookup |
|---|---:|
| `unordered_map` | 41.6 |
| `unordered_map` after `reserve(N)` | 43.3 |
| sorted `vector` + `std::lower_bound` | 131.5 |
| `map` | 474.7 |

### E3: building, N = 10⁶ (ns per insert)

Includes destroying the container (see Method).

| container | ns/insert |
|---|---:|
| `vector` + `reserve(N)` + `push_back` | 0.91 |
| `vector` + `push_back` | 1.65 |
| `list::push_back` | 60.7 |
| `map`, keys `0..N-1` in shuffled order | 561.0 |

### E4: insertion at random positions (total ms)

Insert N values one at a time, each at a random position in `[0, current size]`. The list reaches the position with `std::next(begin, k)`.

| N | vector | list | list ÷ vector |
|---:|---:|---:|---:|
| 1,000 | 0.029 | 0.274 | 9× |
| 5,000 | 0.441 | 26.6 | 60× |
| 20,000 | 8.90 | 636.9 | 72× |

Note: the CSV column is named `ns_per_op` for every experiment, but E4's value is total milliseconds.

## Written answers

### 1. Cache sizes and where each container stops fitting

Approximate data footprint (libstdc++ on 64-bit). A `list<int>` node is 24 bytes (two pointers + int + padding) and the allocator hands out 32-byte blocks, which matches the +32 B node spacing I measured. A `set<int>` node is about 40 bytes, rounded up to 48 by the allocator.

| N | vector (4 B) | list (32 B) | set (~48 B) |
|---:|---:|---:|---:|
| 10³ | 4 KB: L1 | 32 KB: L1 | 48 KB: L1 (edge) |
| 10⁴ | 40 KB: L1 | 320 KB: L2 | 480 KB: L2 |
| 10⁵ | 400 KB: L2 | 3.2 MB: L3 | 4.8 MB: L3 |
| 10⁶ | 4 MB: L3 | 32 MB: RAM | 48 MB: RAM |
| 10⁷ | 40 MB: RAM | 320 MB: RAM | 480 MB: RAM |

(Levels assume a P-core: 48 KB L1d, 1.25 MB L2, 30 MB L3.)

- **Fragmented list** shows a clear step at every level: 0.9 ns (L1) → 6.2 (L2) → 13.7 (L3) → 39.9 (mostly RAM) → 97.6 ns (RAM, plus TLB misses on a 320 MB working set). Because each hop goes to a random address, it pays the full latency of whichever level holds the data, so this curve is close to a direct measurement of the memory hierarchy.
- **Vector** barely moves: 0.34 ns up to 10⁶, then 0.45 ns at 10⁷ when it spills out of L3 into RAM. Sequential access lets the hardware prefetcher fetch lines ahead of use, so the step is small even when the data comes from RAM. At that point the loop is limited by memory bandwidth, not latency.
- **set** jumps from 5.7 to 9.8 ns between 10⁵ and 10⁶, where it leaves L3.
- **In-order list** rises gently (1.3 → 4.2 ns) without a sharp step, for the reason in answer 2.

### 2. Why the in-order list is not as slow as expected, and why fragmenting it hurts so much

When nodes are allocated one after another, the allocator mostly returns increasing, nearby addresses. I checked: walking the in-order list, only about 8–10% of steps are exactly +32 B, but the rest are still small forward jumps. So the traversal moves forward through a compact region of memory. Several nodes share each 64-byte cache line, consecutive nodes are often in lines already fetched, the hardware prefetcher can follow a forward stream, and pages are reused so the TLB hits.

Fragmenting removes all of that. Each `next` pointer leads to a random address, typically in a different cache line and often a different page. The deeper problem is that list traversal is a chain of dependent loads: the address of node k+1 is only known after node k has arrived from memory. The CPU cannot overlap the misses, so it pays the full memory latency once per element, about 100 ns at 10⁷. A vector read at random indices would still be faster, because the indices are known in advance and the CPU can have many misses in flight at once (memory-level parallelism). Pointer chasing gets none of that.

Open question: at N = 10³ the fragmented list (0.91 ns) beat the in-order list (1.34 ns), reproducibly. Both fit in L1, so cache misses cannot explain it. I have not found the cause yet.

### 3. Why sorted-vector lookup beats map even though both are O(log n)

Both do about 20 comparisons for 10⁶ keys, yet the vector was 3.6× faster (131 vs 475 ns).

- **Footprint.** The vector is 4 MB and fits in L3. The map's 10⁶ nodes take about 48 MB and do not, so the lower levels of the tree come from RAM.
- **Hot top levels.** Every binary search starts with the same midpoints, so the first several probes hit the same few cache lines on every query and stay in L1. The tree's root and upper nodes are reused too, but each node is a separate 48-byte allocation scattered across the heap.
- **No pointer chasing.** The next probe in a binary search is computed from indices, not loaded from memory, so the CPU can begin fetching (and speculatively prefetch) the next location before the current comparison resolves. In the map, the next node's address is inside the current node, a dependent load at every level.

`unordered_map` was faster still (42 ns) because a lookup is roughly one hash plus two memory accesses (bucket, then node), instead of about 20 steps.

### 4. What `reserve` changes in E2 and E3, and reallocation count

`reserve` allocates storage up front so later inserts do not have to grow it. It does not change the data or how lookups work.

- **E2 (`unordered_map`).** `reserve(N)` sizes the bucket array for N elements, so building does not have to rehash as it grows. It only affects building. Lookup times were the same within noise (41.6 vs 43.3 ns): both tables end up with a load factor at or below 1, and nodes are still allocated one at a time either way.
- **E3 (`vector`).** Without `reserve`, the vector grows by doubling. Each growth allocates a new buffer, moves every element into it and frees the old one. With `reserve`, there is one allocation and no copying. That roughly halved the build time: 1.65 → 0.91 ns per insert.

**Reallocations for 10⁶ `push_back`s.** libstdc++ doubles the capacity: 1, 2, 4, …, 2²⁰ = 1,048,576. That is **21 allocations**, of which 20 move existing elements into a bigger buffer (confirmed by counting `capacity()` changes during the loop). The elements moved add up to 1 + 2 + … + 2¹⁹ ≈ 10⁶, so on average each element is copied about once. That is why `push_back` is amortized O(1), and why `reserve` saves roughly one copy per element plus 20 allocations.

### 5. E4: where the list spends its time

Inserting into a list is O(1) once you have the iterator, but getting there with `std::next(begin, k)` means following k pointers. Positions are random, so on average a quarter of the final size is walked per insert. And since every insert goes to a random place, the list's traversal order is scattered in memory, the E1b situation. At N = 20,000 the list took 636.9 ms / 20,000 ≈ **32 µs per insert**, about 5,000 hops at ~6 ns each, which matches E1b's per-hop cost at that size.

The vector also does O(n) work per insert, shifting on average the same number of elements one slot right. But that is a single `memmove` over contiguous memory, which runs at memory bandwidth: 8.9 ms / 20,000 ≈ 445 ns to move about 20 KB, roughly 45 GB/s. Same big-O, but the vector's O(n) is a streaming copy and the list's O(n) is a chain of dependent cache misses.

The gap widens with N (9× → 60× → 72×) because the list's per-hop cost climbs as its nodes move from L1 into L2, while the vector's 80 KB at N = 20,000 still sits comfortably in L2.

### 6. Interview question: 10k open orders, iterated every tick, occasionally inserted into

**`std::vector`**, iterated every tick and inserted into rarely, based on these numbers at N = 10⁴:

| container | one full pass over 10k |
|---|---:|
| vector | ~3.4 µs (0.34 ns/elem) |
| list, freshly built | ~22 µs (2.2 ns/elem) |
| list after churn (fragmented) | ~62 µs (6.2 ns/elem) |
| set | ~44 µs (4.4 ns/elem) |

Iteration dominates because it happens every tick, and there the vector is 6–18× faster. A real order book is never "freshly built", so the fragmented-list number is the realistic one. The occasional insert at a random position into a 10k-element vector costs a few hundred nanoseconds (E4 at N = 20k averages 445 ns at sizes up to 20k), much less than one tick's iteration saving. If orders don't need to stay sorted, insertion is a `push_back`, and removal can be swap-with-last-and-pop, both O(1). If orders must be found by id, keep an `unordered_map<id, index>` next to the vector.

Caveat: these numbers use 4-byte `int`s. A real order is closer to 64 bytes, which makes each vector shift 16× larger. Iteration still favours contiguous storage, and if the hot loop reads only one field (such as price), storing that field in its own array (struct of arrays) keeps the iteration as cheap as the `int` case.
