#include "common.h"
#include <fstream>

static mt19937 rng(42);

// Draws n distinct physical cards uniformly from a pool.
int drawCards(vector<Card> pool, int n, Card out[]) {
  shuffle(pool.begin(), pool.end(), rng);
  n = min(n, (int)pool.size());
  for (int i = 0; i < n; ++i) out[i] = pool[i];
  return n;
}

// Times one sameStructure call in nanoseconds, averaged over several repetitions.
double timeSameStructure(const ThrowStructure& lead, const ThrowStructure& f, int reps) {
  volatile bool sink = false;
  auto t0 = chrono::steady_clock::now();
  for (int r = 0; r < reps; ++r) sink = sameStructure(lead, f) ^ sink;
  auto t1 = chrono::steady_clock::now();
  return chrono::duration<double, nano>(t1 - t0).count() / reps;
}

// Picks a random round: Main Suit among H, S, C, D, or None, and a random CR.
void randomRound() {
  string ms = "HSCDO";
  char suit = ms[rng() % ms.size()];
  char cr = RANKS[rng() % 13];
  setRound(suit, cr);
}

// Chooses a random non-trump suit for the current round.
char randomPlainSuit() {
  string s;
  for (char c : SUITS) if (c != mainSuit) s += c;
  return s[rng() % s.size()];
}

// Experiment 1 (paper Fig. 5): block count n of random non-trump leads, the only leads that reach the search.
void blockDistribution(const string& out) {
  const int N = 20000;
  vector<int> hist(30, 0);
  int maxK = 0;
  for (int t = 0; t < N; ++t) {
    randomRound();
    vector<Card> pool = partitionOf(buildDeck(), false, randomPlainSuit());
    int n = 1 + rng() % min(25, (int)pool.size());
    Card lead[30];
    n = drawCards(pool, n, lead);
    int k = blockCount(decompose(lead, n, 1));
    hist[k]++;
    maxK = max(maxK, k);
  }
  ofstream f(out + "/k_hist.dat");
  f << "n count\n";
  for (int k = 1; k <= 12; ++k) f << k << " " << hist[k] << "\n";
  printf("E1 block distribution (Fig. 5): N=%d max n=%d\n", N, maxK);
}

// Experiment 2 (paper Tables IV-V, Fig. 6): permutation search cost for non-trump throws against random all-trump follows.
void searchCost(const string& out) {
  const int N = 20000, REPS = 50;
  map<int, vector<double>> timeByK;
  map<int, long long> maxTriedByK, sumTriedByK;
  vector<double> all;
  long long maxTried = 0, matched = 0;
  double maxP = 0;
  int done = 0;
  while (done < N) {
    randomRound();
    vector<Card> deck = buildDeck();
    vector<Card> plain = partitionOf(deck, false, randomPlainSuit());
    vector<Card> trump = partitionOf(deck, true, 0);
    int n = 2 + rng() % 23;
    if (n > (int)trump.size()) continue;
    Card lead[30], follow[30];
    drawCards(plain, n, lead);
    drawCards(trump, n, follow);
    ThrowStructure ls = decompose(lead, n, 1);
    if (blockCount(ls) < 2) continue;
    ThrowStructure fs = decompose(follow, n, 0);
    double ns = timeSameStructure(ls, fs, REPS);
    long long tried = permutationsTried(ls, fs);
    int k = blockCount(ls);
    timeByK[k].push_back(ns);
    maxTriedByK[k] = max(maxTriedByK[k], tried);
    sumTriedByK[k] += tried;
    all.push_back(ns);
    maxTried = max(maxTried, tried);
    maxP = max(maxP, multinomial(leadBlocks(ls)));
    matched += sameStructure(ls, fs);
    done++;
  }
  ofstream f(out + "/search_k.dat");
  f << "n count meantime_us maxtime_us meantried maxtried\n";
  printf("E2 search cost by n (Table IV):\n   n  count  mean_tried  max_tried  mean_us  max_us\n");
  for (auto& kv : timeByK) {
    double s = 0, mx = 0;
    for (double x : kv.second) { s += x; mx = max(mx, x); }
    double meanUs = s / kv.second.size() / 1000.0, meanTried = (double)sumTriedByK[kv.first] / kv.second.size();
    f << kv.first << " " << kv.second.size() << " " << meanUs << " " << mx / 1000.0 << " " << meanTried << " "
      << maxTriedByK[kv.first] << "\n";
    printf("  %2d  %5zu  %10.2f  %9lld  %7.3f  %6.3f\n", kv.first, kv.second.size(), meanTried, maxTriedByK[kv.first],
           meanUs, mx / 1000.0);
  }
  sort(all.begin(), all.end());
  double sum = 0;
  for (double x : all) sum += x;
  auto pct = [&](double p) { return all[(size_t)(p * (all.size() - 1))]; };
  printf("E2 summary (Table V): N=%zu mean=%.3fus p50=%.3f p95=%.3f p99=%.3f max=%.3f maxTried=%lld maxP=%.0f matched=%lld\n",
         all.size(), sum / all.size() / 1000, pct(0.5) / 1000, pct(0.95) / 1000, pct(0.99) / 1000,
         all.back() / 1000, maxTried, maxP, matched);
}

// Experiment 3 (paper Table VI): constructed inputs at the extremes of the permutation count.
void extremeCases() {
  setRound('H', '7');
  struct Case { const char* name; string lead, follow; };
  vector<Case> cases = {
    {"max_permutations", "S2S2S3S3S4S5S5S6S8S8S9STSTSJSQSQSKSASA", "H2H2H3H4H4H5H6H6H8H9H9HTHJHJHQHKHKHAH7"},
    {"twelve_singles", "S2S3S4S5S6S8S9STSJSQSKSA", "H2H3H4H5H6H8H9HTHJHQHKHA"},
  };
  for (Case& c : cases) {
    Card lead[30], follow[30];
    int n = parseCards(c.lead, lead);
    parseCards(c.follow, follow);
    ThrowStructure ls = decompose(lead, n, 1), fs = decompose(follow, n, 0);
    double ns = timeSameStructure(ls, fs, 2000);
    printf("E3 extreme input (Table VI) %s: M=%d n=%d P=%.0f tried=%lld match=%d time=%.3fus (%.0f ns/ordering)\n",
           c.name, n, blockCount(ls), multinomial(leadBlocks(ls)), permutationsTried(ls, fs),
           (int)sameStructure(ls, fs), ns / 1000, ns / permutationsTried(ls, fs));
  }
}

// Writes a test file with T copies of one valid round for whole-program timing.
void writeInput(const string& path, int T, const string& round) {
  ofstream f(path);
  f << T << "\n";
  for (int t = 0; t < T; ++t) f << "\n" << round;
}

int main(int argc, char** argv) {
  init_precedence();
  string out = argc > 1 ? argv[1] : ".";
  string inputs = argc > 2 ? argv[2] : ".";
  blockDistribution(out);
  searchCost(out);
  extremeCases();
  string sample =
      "O Charles 2 2\nS6S6S7S7 SASKSJST STS8S4S4 S3S5SJSQ\nS9S9 H3D3 C3DT SAD3\nDA DQ DK D4\n"
      "SKS8S5S3 RJC2D2H2 C6C8CJD9 H3CKDTD5\nH7H7 H6H4 HJHQ H9H9\nDJDJ DKH5 D5D4 D6D6\n"
      "D8D8 C4C3 HTH5 D9D7\nC5C5 C6CT H8HQ C7C4\nH8 C7 HA HA\nH2 RJ BJ CK\nDA BJ C8 HK\n"
      "S2S2C2 CQCAD2 HTHJHK C9CQCA\n";
  string heavy =
      "H Alice 7 2\nS2S2S3S3S4S5S5S6S8S8S9STSTSJSQSQSKSASA H2H2H3H4H4H5H6H6H8H9H9HTHJHJHQHKHKHAH7 "
      "C2C2C3C3C4C4C5C5C6C6C8C8C9C9CTCTCJCJCQ D2D2D3D3D4D4D5D5D6D6D8D8D9D9DTDTDJDJDQ\n"
      "C7C7D7D7S7HA HTHQBJRJRJH5 CKCKCACACQH3 DKDKDADADQH8\n";
  writeInput(inputs + "/sample.in", 1, sample);
  writeInput(inputs + "/sample1000.in", 1000, sample);
  writeInput(inputs + "/heavy1000.in", 1000, heavy);
  return 0;
}
