# Corrections to the Published Article

Changes in `paper/main.tex` relative to the previous manuscript revision (the text published in *IAENG IJCS* 53(11), 2026). Every corrected number can be regenerated with `bench/run_all.sh`.

## Theory and numbers

| Item | Before | Corrected | Reason |
|---|---|---|---|
| Block bound, trump partition (Trump round) | n ≤ 16, "tight" | **n ≤ 18**, attained | The bound counted distinct Φ values. The three off-suit Current Rank (CR) kinds all have Φ = 25 but are different cards, so they can be three separate Singles: 12 + 3 + 1 + 2 = 18 kinds. |
| Block bound, natural suit (No-Trump round) | n ≤ 13 | **n ≤ 12** | CR is still displaced from the natural suits in No-Trump rounds (matches the accepted code). |
| Block bound, trump partition (No-Trump round) | n ≤ 3 | **n ≤ 6** | 4 CR kinds + 2 Jokers. |
| Φ in No-Trump rounds | Φ_NT = p(c), natural 1–13, CR "retains natural position" | CR → **14** (all suits), natural ranks p − 𝟙[p > p_CR] → **1–12**, Jokers 15–16 | Contradicted both the code and the paper's own proof. |
| Φ range table | "Unique ranks" column | "Kinds per value" column with separate CR rows | Φ is not injective on kinds. |
| Canonicity lemma | Φ injective in a partition, greedy is "block-count-minimal" | Decomposition is well-defined and puts each kind in exactly one block | The injectivity premise was false, and minimality was not needed or proven. |
| Algorithm 2 (getStructure) | Position-based scan over cards sorted by Φ | Kind-based extraction (longest run, highest on ties) | Sorting by Φ can separate the two copies of a kind or break a tractor (e.g. `HAHAS7S7D7H7H7`, `S7C7S7C7`). Same fix as in `src/solution.cpp`. |
| Algorithm 3 (sameStructure) | "Sort Σ in descending order" | **Ascending** | `next_permutation` from descending order ends after one ordering. |
| Searched cases | All leads searched over S_n | **Only non-trump throws** are searched (new lemma) | Trump throws are won by the leader without calling `sameStructure`. |
| Worst-case search | 16! ≈ 2.09 × 10¹³ | **2,772** orderings per trick, 2,778 per round | Exhaustive enumeration of all 3¹² = 531,441 single-suit leads (multinomial coefficient 11!/(1!·5!·5!)). |
| No-Trump search space | 13! ≈ 6.23 × 10⁹ | Same 2,772 bound applies | Follows from the corrected bounds. |
| Complexity | O(M log M + n!) | **O(M⁴ + n!·n·M)** | Decomposition costs O(M²K²) ⊆ O(M⁴), and each ordering costs O(n·t). Still FPT in n. |
| Reduction vs. naive | "12 orders of magnitude" (25!/16!) | ≈ **9** orders (25!/18!); ≈ 22 orders to the 2,772 orderings actually examined | Follows from n ≤ 18. |
| First-Fit lemma / correctness theorem | Claimed full soundness and completeness | Proven: every distinct ordering is enumerated exactly once, and First-Fit never loses a valid tractor assignment. The fixed priority for single/pair requirements is validated by SPOJ acceptance, not proven. | The earlier inductive proof did not establish completeness for the single/pair priority. |
| "Pair … from a Tractor or a Triple" | — | Triple removed | No triples exist in a two-deck game. |

## Experiments

The earlier experiments came from a Python simulation (`src/eval.ipynb`, now removed) that modeled a 32-card, 16-rank trump deck. It omitted the 6 off-suit CR cards, used no seed, did not use the solver's code, and did not reproduce the paper's own numbers (it printed 52.62 / 34.74 / 12.63 % for the latency zones, while the paper reported 48.80 / 31.21 / 19.99 %). The latency harness behind the 0.31 µs / 36 µs figures and the "naive baseline" was not in the repository. All of these results are replaced with seeded measurements that call the solver's functions directly (`bench/`):

| Item | Before | Corrected |
|---|---|---|
| Hardware / compiler | AMD Ryzen 7 5825U, `g++ -O2 -std=c++17` | Intel Core i5-13450HX, g++ 16.2.0 `-O2 -static -std=c++17` |
| Block distribution | 16-rank trump simulation, max n = 16 | 20,000 random non-trump leads, max n = 12 |
| Latency zones (n ≤ 9 / 10–12 / > 12) and tractor % | 48.80 / 31.21 / 19.99 %, 6.85 / 8.1 / 9.31 % | Removed (artifacts of the flawed simulation). Replaced by search cost per n. |
| Latency statistics | mean 0.31 µs, max 36 µs (1 µs timer) | mean 1.435 µs, P50 0.056, P95 6.312, P99 19.886, max 90.746 µs (ns timer, 50 reps) |
| Adversarial inputs | 16 singles / 24-card tractor / mixed, all < 1 µs | 2,772-ordering worst case: 45.096 µs. Twelve singles: 0.020 µs. |
| Naive baseline | "Measured for M ≤ 8 (N = 6,378); infeasible beyond M ≈ 12 (12! exceeds 10⁶ cap)" | Removed (no harness; also 10! already exceeds a 10⁶ cap). The comparison is now theoretical only. |
| Operation estimate | ≈ 3.6 × 10³ ops (from 36 µs) | Whole-program heavy round ≈ 78 µs ≈ 7,800 ops |
| SPOJ | 10 submissions (Jan 2026), 0.00–0.01 s, 5.2 MB | 10 submissions (7 Dec 2026), all accepted, 0.00 s, 316–536 KB |

## Build fix
`paper/main.tex` defines `\localonecolumn` so that the `[H]` algorithms inside minipages compile with current algorithm2e releases, which reject `[H]` in two-column mode. The earlier source fails to compile with them.
