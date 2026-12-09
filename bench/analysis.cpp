#include "common.h"

// Prints a block order such as (6, 4, 4).
string orderText(const vector<int>& order) {
  string s = "(";
  for (size_t i = 0; i < order.size(); ++i) s += (i ? ", " : "") + to_string(order[i]);
  return s + ")";
}

// Runs one block order through the matching rules and prints the remaining tractor lengths after each block.
void traceOrder(const vector<int>& order, const ThrowStructure& follow) {
  vector<vector<int>> steps;
  bool ok = satisfies(order, follow, &steps);
  printf("  order %s:", orderText(order).c_str());
  for (size_t i = 0; i < steps.size(); ++i) {
    printf(" block %d -> R=(", order[i]);
    for (size_t j = 0; j < steps[i].size(); ++j) printf("%s%d", j ? "," : "", steps[i][j]);
    printf(")");
  }
  printf(" => %s\n", ok ? "success" : "fail");
}

// Decomposes a lead and a follow and shows every listed order plus the sameStructure verdict.
void matchingExample(const char* title, const string& lead, const string& follow, const vector<vector<int>>& orders) {
  Card l[30], f[30];
  int n = parseCards(lead, l), m = parseCards(follow, f);
  ThrowStructure ls = decompose(l, n, 1), fs = decompose(f, m, 0);
  printf("%s\n  lead   %s -> %s\n  follow %s -> %s\n", title, lead.c_str(), describe(ls).c_str(), follow.c_str(), describe(fs).c_str());
  for (const vector<int>& o : orders) traceOrder(o, fs);
  printf("  sameStructure = %s, orderings examined = %lld of %.0f\n\n", sameStructure(ls, fs) ? "true" : "false",
         permutationsTried(ls, fs), multinomial(leadBlocks(ls)));
}

// Prints the getStructure decomposition of one card string and its permutation count.
void decompositionExample(const char* title, const string& cards) {
  Card c[30];
  int n = parseCards(cards, c);
  ThrowStructure t = decompose(c, n, 1);
  printf("%s %s\n  result: %s, n = %d, P = %.0f\n", title, cards.c_str(), describe(t).c_str(), blockCount(t),
         multinomial(leadBlocks(t)));
}

// Section A: worked examples, computed with the functions of solution.cpp.
void workedExamples() {
  printf("=== A. Worked examples (Main Suit H, CR 7) ===\n\n");
  setRound('H', '7');

  Card c[30];
  string lead = "RJRJBJBJH7H7HQHQHJHJH9H9H6H6HAH2";
  int n = parseCards(lead, c);
  ThrowStructure t = decompose(c, n, 1);
  printf("Trump decomposition: %s\n  sorted:", lead.c_str());
  for (int i = 0; i < n; ++i) printf(" %c%c=%d", c[i].suit, c[i].rank, c[i].val);
  printf("\n  result: %s, n = %d\n\n", describe(t).c_str(), blockCount(t));

  matchingExample("First-Fit needs a different order", "S2S2S3S3S4S4S9S9STSTSQSQSKSK", "H2H2H3H3H4H4H5H5HTHTHJHJHQHQ",
                  {{6, 4, 4}, {4, 4, 6}});
  matchingExample("Order (4, 6) fails, (6, 4) succeeds", "S2S2S3S3S4S4S9S9STST", "H2H2H3H3H4H4H9H9HTHT", {{4, 6}, {6, 4}});

  decompositionExample("Several CR cards with value 25:", "HAHAS7S7D7H7H7");
  decompositionExample("Several CR cards with value 25:", "S7C7S7C7D7D7");
  decompositionExample("Maximum orderings, 19 cards:", "S2S2S3S3S4S5S5S6S8S8S9STSTSJSQSQSKSASA");
  decompositionExample("20-card example:", "S2S2S3S3S4S4S5S6S6S8S8S9STSTSJSQSQSKSASA");
  printf("\n");
}

struct Enumeration {
  vector<int> kinds;
  int maxCards = 25;
  int bestK = 0;
  double bestP = 0;
  string bestKDesc, bestPDesc;
  vector<double> bestPByCards = vector<double>(26, 0);
  map<int, int> blocks;
};

// Text form of a block multiset, e.g. "1x5 2x5 4x1".
string blocksText(const map<int, int>& b) {
  string s;
  for (auto& kv : b) s += to_string(kv.first) + "x" + to_string(kv.second) + " ";
  return s;
}

double multinomialOf(const map<int, int>& b) {
  vector<int> v;
  for (auto& kv : b) for (int i = 0; i < kv.second; ++i) v.push_back(kv.first);
  return multinomial(v);
}

void addBlock(Enumeration& e, int size, int delta) {
  e.blocks[size] += delta;
  if (e.blocks[size] == 0) e.blocks.erase(size);
}

// Closes a run of consecutive pair values: one pair, or one tractor of twice the run length.
void closeRun(Enumeration& e, int run, int delta) {
  if (run == 1) addBlock(e, 2, delta);
  else if (run >= 2) addBlock(e, 2 * run, delta);
}

// Enumerates every card multiset of a partition and decomposes it as the problem defines (identical cards adjacent).
void enumerate(Enumeration& e, size_t value, int cards, int run) {
  if (value == e.kinds.size()) {
    closeRun(e, run, 1);
    int k = 0;
    for (auto& kv : e.blocks) k += kv.second;
    double p = multinomialOf(e.blocks);
    if (k > e.bestK) { e.bestK = k; e.bestKDesc = blocksText(e.blocks); }
    if (p > e.bestP) { e.bestP = p; e.bestPDesc = blocksText(e.blocks); }
    e.bestPByCards[cards] = max(e.bestPByCards[cards], p);
    closeRun(e, run, -1);
    return;
  }
  for (int pairs = 0; pairs <= e.kinds[value]; ++pairs)
    for (int singles = 0; pairs + singles <= e.kinds[value]; ++singles) {
      int total = cards + 2 * pairs + singles;
      if (total > e.maxCards) continue;
      addBlock(e, 1, singles);
      if (pairs == 0) {
        closeRun(e, run, 1);
        enumerate(e, value + 1, total, 0);
        closeRun(e, run, -1);
      } else {
        addBlock(e, 2, pairs - 1);
        enumerate(e, value + 1, total, run + 1);
        addBlock(e, 2, -(pairs - 1));
      }
      addBlock(e, 1, -singles);
    }
}

// Section B: exhaustive enumeration behind Lemma 2 (block bounds) and Lemma 3 (2772 orderings).
void enumerations() {
  printf("=== B. Exhaustive enumeration (decomposition as the problem defines it) ===\n\n");
  struct Partition { const char* name; vector<int> kinds; };
  vector<int> trumpMain(16, 1);
  trumpMain[12] = 3;
  vector<Partition> parts = {
      {"Trump, Trump round (values 13-28)", trumpMain},
      {"One non-trump suit (values 1-12)", vector<int>(12, 1)},
      {"Trump, No-Trump round (values 14-16)", {4, 1, 1}},
  };
  Enumeration nonTrump;
  for (Partition& p : parts) {
    Enumeration e;
    e.kinds = p.kinds;
    enumerate(e, 0, 0, 0);
    printf("%s\n  max n = %d (%s)\n  max P = %.0f (%s)\n\n", p.name, e.bestK, e.bestKDesc.c_str(), e.bestP,
           e.bestPDesc.c_str());
    if (p.kinds.size() == 12) nonTrump = e;
  }
  printf("Max P by number of non-trump lead cards:\n ");
  for (int n = 1; n <= 24; ++n) printf(" M=%d:%.0f", n, nonTrump.bestPByCards[n]);
  vector<double> best(26, 0);
  for (int s = 1; s <= 25; ++s)
    for (int n = 1; n <= min(s, 24); ++n) best[s] = max(best[s], best[s - n] + nonTrump.bestPByCards[n]);
  printf("\nMax total orderings for one follower in one round (25 cards): %.0f\n\n", best[25]);
}

// Section C: the same search over one non-trump suit using getStructure exactly as implemented.
void implementationEnumeration() {
  printf("=== C. Exhaustive enumeration with getStructure from solution.cpp ===\n\n");
  setRound('H', '7');
  vector<string> codes;
  for (char r : RANKS) if (r != '7') codes.push_back(string("S") + r);
  double best = 0;
  string bestCards;
  vector<double> byCards(26, 0);
  for (long long mask = 0; mask < 531441; ++mask) {
    long long x = mask;
    string cards;
    for (int v = 0; v < 12; ++v) { int copies = x % 3; x /= 3; for (int c = 0; c < copies; ++c) cards += codes[v]; }
    if (cards.empty()) continue;
    Card arr[30];
    int n = parseCards(cards, arr);
    double p = multinomial(leadBlocks(decompose(arr, n, 1)));
    byCards[n] = max(byCards[n], p);
    if (p > best) { best = p; bestCards = cards; }
  }
  vector<double> round(26, 0);
  for (int s = 1; s <= 25; ++s)
    for (int n = 1; n <= min(s, 24); ++n) round[s] = max(round[s], round[s - n] + byCards[n]);
  printf("Max P = %.0f, attained by %s\nMax per round = %.0f\n", best, bestCards.c_str(), round[25]);
}

int main() {
  init_precedence();
  workedExamples();
  enumerations();
  implementationEnumeration();
  return 0;
}
