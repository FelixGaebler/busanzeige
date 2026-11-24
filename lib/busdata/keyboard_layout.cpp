#include "keyboard_layout.h"

#define K(c) {#c, (#c)[0], 32}
#define KS(s, c) {s, c, 32}

static const Key L0[] = {K(q), K(w), K(e), K(r), K(t), K(z), K(u), K(i), K(o), K(p)};
static const Key L1[] = {K(a), K(s), K(d), K(f), K(g), K(h), K(j), K(k), K(l), {"<", KEY_BACKSPACE, 32}};
static const Key L2[] = {{"ABC", KEY_SHIFT, 48}, K(y), K(x), K(c), K(v), K(b), K(n), K(m), {".", '.', 48}};
static const Key U0[] = {K(Q), K(W), K(E), K(R), K(T), K(Z), K(U), K(I), K(O), K(P)};
static const Key U1[] = {K(A), K(S), K(D), K(F), K(G), K(H), K(J), K(K), K(L), {"<", KEY_BACKSPACE, 32}};
static const Key U2[] = {{"abc", KEY_SHIFT, 48}, K(Y), K(X), K(C), K(V), K(B), K(N), K(M), {"-", '-', 48}};
static const Key LAST_ALPHA[] = {{"123", KEY_PAGE, 64}, {"", ' ', 96}, {"Abbr.", KEY_CANCEL, 80}, {"OK", KEY_OK, 80}};

static const Key S0[] = {K(1), K(2), K(3), K(4), K(5), K(6), K(7), K(8), K(9), K(0)};
static const Key S1[] = {KS("!", '!'), KS("@", '@'), KS("#", '#'), KS("$", '$'), KS("%", '%'),
                         KS("&", '&'), KS("*", '*'), KS("-", '-'), KS("_", '_'), {"<", KEY_BACKSPACE, 32}};
static const Key S2[] = {{"1/2", KEY_SHIFT, 48}, KS("+", '+'), KS("=", '='), KS("?", '?'), KS(",", ','),
                         KS(":", ':'), KS(";", ';'), KS("/", '/'), {".", '.', 48}};
static const Key T0[] = {KS("(", '('), KS(")", ')'), KS("'", '\''), KS("\"", '"'), KS("<", '<'),
                         KS(">", '>'), KS("[", '['), KS("]", ']'), KS("{", '{'), KS("}", '}')};
static const Key T1[] = {KS("~", '~'), KS("^", '^'), KS("|", '|'), KS("\\", '\\'), KS("`", '`'),
                         KS("_", '_'), KS("-", '-'), KS("*", '*'), KS("#", '#'), {"Del", KEY_BACKSPACE, 32}};
static const Key T2[] = {{"2/2", KEY_SHIFT, 48}, KS("$", '$'), KS("%", '%'), KS("&", '&'), KS("@", '@'),
                         KS("!", '!'), KS("=", '='), KS("?", '?'), {".", '.', 48}};
static const Key LAST_SYM[] = {{"abc", KEY_PAGE, 64}, {"", ' ', 96}, {"Abbr.", KEY_CANCEL, 80}, {"OK", KEY_OK, 80}};

#define ROW(a) {a, sizeof(a) / sizeof(a[0])}
struct RowDef {
  const Key* keys;
  int n;
};
static const RowDef PAGES[4][KB_ROWS] = {
    {ROW(L0), ROW(L1), ROW(L2), ROW(LAST_ALPHA)},
    {ROW(U0), ROW(U1), ROW(U2), ROW(LAST_ALPHA)},
    {ROW(S0), ROW(S1), ROW(S2), ROW(LAST_SYM)},
    {ROW(T0), ROW(T1), ROW(T2), ROW(LAST_SYM)},
};

const Key* keyRow(KbPage page, int row, int& count) {
  const RowDef& r = PAGES[int(page)][row];
  count = r.n;
  return r.keys;
}

int keyAt(KbPage page, int x, int y) {
  if (y < KB_TOP || y >= KB_TOP + KB_ROWS * KB_ROW_H || x < 0) return KEY_NONE;
  int n;
  const Key* k = keyRow(page, (y - KB_TOP) / KB_ROW_H, n);
  for (int i = 0, left = 0; i < n; left += k[i++].w)
    if (x < left + k[i].w) return k[i].code;
  return KEY_NONE;
}
