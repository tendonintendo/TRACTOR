#ifndef TRACTOR_COMMON_H
#define TRACTOR_COMMON_H

#define main solve_main
#include "../src/solution.cpp"
#undef main

#include <chrono>
#include <cstdio>
#include <map>
#include <random>
#include <vector>

static const string RANKS = "23456789TJQKA";
static const string SUITS = "SHCD";

// Sets the Main Suit and CR used by cardValue and isTrumpCard.
inline void setRound(char suit, char cr) {
  mainSuit = suit;
  CR = cr;
}

// Builds the 108-card two-deck pack with values for the current round.
inline vector<Card> buildDeck() {
  vector<Card> deck;
  for (int copy = 0; copy < 2; ++copy) {
    for (char s : SUITS)
      for (char r : RANKS) { Card c; c.suit = s; c.rank = r; c.val = cardValue(c); deck.push_back(c); }
    Card rj; rj.suit = 'R'; rj.rank = 'J'; rj.val = cardValue(rj); deck.push_back(rj);
    Card bj; bj.suit = 'B'; bj.rank = 'J'; bj.val = cardValue(bj); deck.push_back(bj);
  }
  return deck;
}

// Returns the cards of one partition: trump cards, or non-trump cards of one suit.
inline vector<Card> partitionOf(const vector<Card>& deck, bool trump, char suit) {
  vector<Card> out;
  for (const Card& c : deck)
    if (trump ? isTrumpCard(c) : (!isTrumpCard(c) && c.suit == suit)) out.push_back(c);
  return out;
}

// Parses a card string such as "S2S2H7" into cards valued for the current round.
inline int parseCards(const string& s, Card out[]) {
  int n = 0;
  for (size_t i = 0; i + 1 < s.size(); i += 2) { Card c; c.suit = s[i]; c.rank = s[i + 1]; c.val = cardValue(c); out[n++] = c; }
  return n;
}

// Sorts cards and decomposes them with solve.cpp's getStructure.
inline ThrowStructure decompose(Card cards[], int n, int lead) {
  sort(cards, cards + n, cardCompare);
  return getStructure(cards, n, lead);
}

inline int blockCount(const ThrowStructure& t) { return t.tractorCount + t.pairs + t.singles; }

// Collects the lead block sizes in ascending order, as sameStructure does.
inline vector<int> leadBlocks(const ThrowStructure& t) {
  vector<int> b;
  for (int i = 0; i < t.tractorCount; ++i) b.push_back(t.tractorLengths[i]);
  for (int i = 0; i < t.pairs; ++i) b.push_back(2);
  for (int i = 0; i < t.singles; ++i) b.push_back(1);
  sort(b.begin(), b.end());
  return b;
}

// Number of distinct permutations of a block multiset.
inline double multinomial(const vector<int>& b) {
  map<int, int> m;
  for (int x : b) m[x]++;
  double r = 1;
  for (int i = 2; i <= (int)b.size(); ++i) r *= i;
  for (auto& kv : m) for (int i = 2; i <= kv.second; ++i) r /= i;
  return r;
}

// Applies the matching rules of sameStructure to one block order; optionally records remaining tractor lengths.
inline bool satisfies(const vector<int>& order, const ThrowStructure& f, vector<vector<int>>* steps = nullptr) {
  int pairsLeft = f.pairs * 2, singlesLeft = f.singles;
  vector<int> parts(f.tractorLengths, f.tractorLengths + f.tractorCount);
  auto take = [&](int need) {
    for (int& p : parts) if (p >= need) { p -= need; return true; }
    return false;
  };
  for (int need : order) {
    bool ok;
    if (need >= 4) ok = take(need);
    else if (need == 2) ok = pairsLeft > 0 ? (pairsLeft -= 2, true) : take(2);
    else if (singlesLeft > 0) { singlesLeft--; ok = true; }
    else if (pairsLeft > 0) { pairsLeft--; ok = true; }
    else ok = take(1);
    if (steps) steps->push_back(parts);
    if (!ok) return false;
  }
  return true;
}

// Counts how many permutations sameStructure examines before it stops.
inline long long permutationsTried(const ThrowStructure& lead, const ThrowStructure& f) {
  vector<int> b = leadBlocks(lead);
  long long tried = 0;
  do { tried++; if (satisfies(b, f)) break; } while (next_permutation(b.begin(), b.end()));
  return tried;
}

// Formats a decomposition as "tractors [..] pairs p singles s".
inline string describe(const ThrowStructure& t) {
  string s = "tractors [";
  for (int i = 0; i < t.tractorCount; ++i) s += (i ? "," : "") + to_string(t.tractorLengths[i]);
  return s + "] pairs " + to_string(t.pairs) + " singles " + to_string(t.singles);
}

#endif
