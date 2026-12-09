# Deterministic Isomorphic Validation of Composite Card Structures

> [!IMPORTANT]
> **This is the corrected version.** The article as published in *IAENG IJCS* 53(11) contains errors in its block bounds (n ≤ 16 should be n ≤ 18), search-space and complexity figures, and experimental results. Where they differ, the figures and proofs in this repository (`paper/`, `bench/`) supersede the published text. See [CORRECTIONS.md](CORRECTIONS.md) for the full list of changes.
>
> I found these mistakes while writing my undergraduate thesis, which revisited this work. Re-deriving the bounds and rebuilding the experiments as a seeded, reproducible harness showed where the original analysis fell short, so I am publishing the corrections openly here.

This repository holds the C++ implementation, the reproducible benchmark harness, and the **corrected** manuscript of:

> M. R. P. Kuncoro and R. Soelaiman, "Deterministic Isomorphic Validation of Composite Card Structures in Non-Monotonic Rank Hierarchies," *IAENG International Journal of Computer Science*, vol. 53, no. 11, pp. 4451–4469, 2026.

`paper/` holds the corrected manuscript (LaTeX source and PDF).

## The Solution
`src/solution.cpp` is a complete, accepted solution to [SPOJ TRACTOR – Game Simulator](https://www.spoj.com/problems/TRACTOR/) (problem 5157). It was accepted in 10 of 10 submissions, with a recorded time of 0.00 s and 316–536 KB of memory ([profile](https://www.spoj.com/users/rengga_f_101/)).

A greedy matcher with one fixed order can fail on composite plays ("Throws"), because the order in which lead blocks consume the follower's tractors matters. The engine has three stages:

1. **Rank normalization.** `cardValue` maps every card to an integer Φ so that strength comparison and tractor adjacency are single arithmetic checks (trump round: 1–28; No-Trump round: 1–12, 14–16).
2. **Greedy decomposition.** `getStructure` splits a play into tractors (longest first, highest on ties), pairs, and singles. It works on card *kinds* (suit + rank), not sorted positions, because several kinds can share a Φ value (the off-suit Current Rank cards share Φ = 25).
3. **Permutative matching.** `sameStructure` tries every *distinct* ordering of the lead's block multiset (`std::next_permutation` from ascending order) against the follower's blocks.

## Key Results (corrected)
- Number of blocks n is at most the number of distinct card kinds in the lead's partition: **18** (trumps, Trump round), **12** (one non-trump suit), **6** (trumps, No-Trump round). All three are attainable.
- Only **non-trump throws** reach the permutation search. Trump throws are won by the leader without matching. The number of orderings examined is the multinomial coefficient of the block composition, at most **2,772** per trick and 2,778 per round (exhaustive enumeration of all 3¹² single-suit leads).
- Running time is O(M⁴ + n!·n·M) for M cards per player, which is fixed-parameter tractable in n.
- Over 20,000 seeded random non-trump throws, one `sameStructure` call takes 1.435 µs on average (max 90.746 µs) on an Intel Core i5-13450HX.

## Contents
- `src/solution.cpp`: the accepted SPOJ solution.
- `bench/`: harness that reproduces every computed number in the paper.
  - `common.h`: includes `solution.cpp` and adds deck and partition helpers.
  - `analysis.cpp`: worked examples and the exhaustive enumerations behind Lemmas 2–3.
  - `benchmark.cpp`: seeded (`mt19937`, seed 42) experiments for Fig. 5–6 and Tables IV–VI, plus generated whole-program test inputs.
  - `run_all.sh`: builds everything and writes `bench/results/`.
- `paper/`: corrected LaTeX source (`main.tex`, `IAENGtran.cls`, `images/`) and compiled `main.pdf`.

## Build and Reproduce
```bash
g++ -O2 -std=c++17 src/solution.cpp -o tractor_solver
./tractor_solver < input.txt

bash bench/run_all.sh   # requires g++ with C++17
```
Block and permutation counts are deterministic. Times depend on hardware and system load and will differ slightly from the paper; the paper reports the run of 7 December 2026.
