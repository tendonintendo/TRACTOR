#!/usr/bin/env bash
# Reproduces every computed number, table, and figure of the paper's analysis and experiments.
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p bin results

CXX="g++ -O2 -static -std=c++17"
$CXX -o bin/solution ../src/solution.cpp
$CXX -o bin/analysis analysis.cpp
$CXX -o bin/benchmark benchmark.cpp

echo "[1/4] Worked examples and exhaustive enumeration (Lemmas 2-3) -> results/analysis.txt"
./bin/analysis > results/analysis.txt

echo "[2/4] Benchmarks (Fig. 5-6, Tables IV-VI) -> results/benchmark.txt, results/*.dat"
./bin/benchmark results results > results/benchmark.txt

echo "[3/4] Sample input of the problem -> results/sample.out"
./bin/solution < results/sample.in > results/sample.out
if printf 'Case #1:\n50\n3 2 Alice\n' | diff -q --strip-trailing-cr - results/sample.out > /dev/null; then
  echo "      output matches the expected sample output"
else
  echo "      WARNING: output differs from the expected sample output"
fi

echo "[4/4] Whole-program time, five runs per file -> results/timing.txt"
TIMEFORMAT=%R
: > results/timing.txt
for f in sample1000 heavy1000; do
  runs=$(for i in 1 2 3 4 5; do { time ./bin/solution < "results/$f.in" > /dev/null; } 2>&1; done | sort -n | tr '\n' ' ')
  echo "$f (seconds, sorted): $runs" >> results/timing.txt
done

echo "Done. See bench/results/."
