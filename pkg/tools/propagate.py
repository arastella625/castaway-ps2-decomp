#!/usr/bin/env python3
"""Name PS2 functions by spreading out from the proven names in config/symbols.txt.

Four kinds of evidence, each computed on its own, then combined:
  calls   a named function calls something in the same position in both builds
  order   it sits between two named neighbours from one Wii source file
  vtable  it fills a slot of a vtable that is lined up with a Wii one
  body    its offsets, constants, strings and named calls look like one Wii function's most

A name is proposed only where no kind names something else. --holdout hides a fifth of the
proven functions at a time and counts how often each combination names them right, which is
how the tiers in pkg/README.md were chosen.

Usage: propagate.py <features.json> <wii_funcs.json> <symbols.txt> <names.csv> [options]
features.json comes from code_features.py. Standard library only; see pkg/README.md.
"""
import argparse, bisect, csv, json, math, random, re
from collections import Counter, defaultdict

import mangle

ACCEPTED = ('high', 'medium', 'vtable', 'vtorder', 'vtctor', 'matched', 'propagated', 'order')
SKIP = re.compile(r'^(_savegpr|_restgpr|_savefpr|_restfpr|__save|__rest|__ptmf|__construct_array|__destroy_arr)')
NOT_A_SLOT = re.compile(r'^(0x|0$|__pure_virtual|__cxa_pure)')


def lcs(a, b):
    """Index pairs of a longest common subsequence."""
    t = [[0] * (len(b) + 1) for _ in range(len(a) + 1)]
    for i in range(len(a) - 1, -1, -1):
        for j in range(len(b) - 1, -1, -1):
            t[i][j] = t[i + 1][j + 1] + 1 if a[i] == b[j] else max(t[i + 1][j], t[i][j + 1])
    i = j = 0
    out = []
    while i < len(a) and j < len(b):
        if a[i] == b[j]:
            out.append((i, j))
            i, j = i + 1, j + 1
        elif t[i + 1][j] >= t[i][j + 1]:
            i += 1
        else:
            j += 1
    return out


class Data:
    def __init__(self, features):
        d = json.load(open(features, encoding='utf-8'))
        self.ps2, self.wii = d['ps2'], d['wii']
        self.tables = d['ps2_tables']
        self.vt = d['wii_tables']
        self.order = sorted(self.ps2)
        self.pos = {a: i for i, a in enumerate(self.order)}
        self.wii_order = sorted((n for n, f in self.wii.items() if f['addr']), key=lambda n: self.wii[n]['addr'])
        self.wii_pos = {n: i for i, n in enumerate(self.wii_order)}
        copies = Counter(f['code'] for f in self.ps2.values() if f['code'])
        # a short body several functions share matches anything: no evidence for its name
        self.trivial = {a for a, f in self.ps2.items()
                        if f['size'] <= 16 and (not f['code'] or copies[f['code']] > 1) or f['size'] <= 8}
        self.ps2_calls = {a: f['calls'] for a, f in self.ps2.items()}
        self.wii_calls = {n: [c for c in f['calls'] if not SKIP.match(c)] for n, f in self.wii.items()}
        self.ps2_callers, self.wii_callers = defaultdict(set), defaultdict(set)
        for a, cs in self.ps2_calls.items():
            for c in cs:
                self.ps2_callers[c].add(a)
        for n, cs in self.wii_calls.items():
            for c in cs:
                self.wii_callers[c].add(n)
        self.only_ps2, self.only_wii = {}, {}
        self.wii_where = defaultdict(list)
        for k in sorted(self.vt):
            for i, s in enumerate(self.vt[k]):
                if not NOT_A_SLOT.match(s):
                    self.wii_where[s].append((k, i))

    def string_clash(self, a, n, strings):
        """True if a string only a uses on PS2, and only one function uses on Wii, isn't n's."""
        if not self.only_ps2:
            users = [defaultdict(set), defaultdict(set)]
            for x, f in self.ps2.items():
                for s in f['strings']:
                    users[0][norm(s)].add(x)
            for x, ss in strings.items():
                for s in ss:
                    users[1][norm(s)].add(x)
            self.only_ps2, self.only_wii = ({s: next(iter(u)) for s, u in t.items() if len(u) == 1} for t in users)
        return any(self.only_ps2.get(s) == a and self.only_wii.get(s, n) != n
                   for s in map(norm, self.ps2[a]['strings']))

    def size_ok(self, a, n):
        return 0.25 <= (self.ps2[a]['size'] + 16) / (self.wii[n]['size'] + 16) <= 4


def calls_evidence(d, names, known):
    """{ps2: {wii: set of callers}}. known: Wii names that already have an address."""
    votes = defaultdict(lambda: defaultdict(set))

    def pair(a, xs, ys):
        for x, y in zip(xs, ys):
            if x not in names and x in d.ps2 and y in d.wii and y not in known and d.size_ok(x, y):
                votes[x][y].add(a)

    for a, n in names.items():
        if a not in d.ps2 or n not in d.wii:
            continue
        pc, wc = d.ps2_calls[a], d.wii_calls[n]
        if not pc or not wc or len(pc) > 150 or len(wc) > 300:
            continue
        if len(pc) == len(wc):
            if all(names.get(x, y) == y and (y not in known or names.get(x) == y) for x, y in zip(pc, wc)):
                pair(a, pc, wc)
                continue
        marks = lcs([names.get(x, x) for x in pc], wc)
        ends = [(-1, -1)] + marks + [(len(pc), len(wc))]
        for (i0, j0), (i1, j1) in zip(ends, ends[1:]):
            # a named call on one side only was inlined, or is the other platform's
            xs = [x for x in pc[i0 + 1:i1] if x not in names]
            ys = [y for y in wc[j0 + 1:j1] if y not in known]
            if xs and len(xs) == len(ys):
                pair(a, xs, ys)
    return {x: dict(v) for x, v in votes.items()}


def order_evidence(d, names, known):
    """{ps2: wii} between two consecutive named functions from one Wii file."""
    keys = sorted((a for a in names if a in d.pos and names[a] in d.wii_pos and a not in d.trivial), key=d.pos.get)
    got, claims = {}, Counter()
    for a, b in zip(keys, keys[1:]):
        na, nb = names[a], names[b]
        if d.wii[na]['file'] != d.wii[nb]['file'] or d.wii_pos[nb] <= d.wii_pos[na]:
            continue
        xs = [x for x in d.order[d.pos[a] + 1:d.pos[b]] if x not in names]
        ys = [y for y in d.wii_order[d.wii_pos[na] + 1:d.wii_pos[nb]] if y not in known]
        if xs and len(xs) == len(ys) and len(xs) <= 12:
            for x, y in zip(xs, ys):
                got[x] = y
                claims[y] += 1
    return {x: y for x, y in got.items() if claims[y] == 1}


def vtable_evidence(d, names, known):
    """{ps2: wii} for slots of tables lined up by at least two named slots."""
    cand = defaultdict(set)
    for _, slots in d.tables:
        votes = Counter()
        for i, p in enumerate(slots):
            for k, j in d.wii_where.get(names.get(p), ()):
                if j - i >= 2:
                    votes[k, j - i] += 1
        good = []
        for (k, off), v in votes.items():
            w = d.vt[k]
            if v < 2 or off + len(slots) > len(w) or off != 2 and off + len(slots) != len(w):
                continue
            clash = sum(p in names and w[off + i] != names[p] for i, p in enumerate(slots))
            if clash == 0:
                good.append((v, k, off))
        if not good:
            continue
        top = max(g[0] for g in good)
        for i, p in enumerate(slots):
            syms = {d.vt[k][off + i] for v, k, off in good if v == top}
            if p not in names and len(syms) == 1:
                s = syms.pop()
                if not NOT_A_SLOT.match(s) and s in d.wii and s not in known:
                    cand[p].add(s)
    one = {p: next(iter(s)) for p, s in cand.items() if len(s) == 1}
    n = Counter(one.values())
    return {p: s for p, s in one.items() if n[s] == 1}


def norm(s):
    return s.replace('Wii', '@').replace('PS2', '@').replace('wii', '@').replace('ps2', '@')


class Bodies:
    """Cosine similarity of token bags, each token weighted by how rare it is."""

    def __init__(self, d, names, strings):
        back = {n: a for a, n in names.items()}
        P, W = {}, {}
        for a, f in d.ps2.items():
            t = {k: 1 + math.log(v) for k, v in f['tokens'].items()}
            t.update(('s' + norm(s), 2) for s in f['strings'])
            t.update(('c' + names[c], 2) for c in f['calls'] if c in names)
            t.update(('r' + names[c], 2) for c in sorted(d.ps2_callers.get(a, ())) if c in names)
            P[a] = t
        for n, f in d.wii.items():
            t = {k: 1 + math.log(v) for k, v in f['tokens'].items()}
            t.update(('s' + norm(s), 2) for s in strings.get(n, ()))
            t.update(('c' + c, 2) for c in d.wii_calls[n] if c in back)
            t.update(('r' + c, 2) for c in sorted(d.wii_callers.get(n, ())) if c in back)
            W[n] = t
        df = Counter(k for t in list(P.values()) + list(W.values()) for k in t)
        total = len(P) + len(W)
        idf = {k: math.log(total / c) for k, c in df.items()}
        self.P = {a: self._unit({k: v * idf[k] for k, v in t.items()}) for a, t in P.items()}
        self.W = {n: self._unit({k: v * idf[k] for k, v in t.items()}) for n, t in W.items()}
        self.weight = {a: len(t) for a, t in P.items()}
        self.index = defaultdict(list)
        for n, t in self.W.items():
            for k, v in t.items():
                if df[k] < 1500:
                    self.index[k].append((n, v))
        self.d = d

    @staticmethod
    def _unit(t):
        s = math.sqrt(sum(v * v for v in t.values())) or 1
        return {k: v / s for k, v in t.items()}

    def sim(self, a, n):
        p, w = self.P[a], self.W[n]
        return sum(v * w[k] for k, v in p.items() if k in w)

    def best(self, a, known):
        """(wii, similarity, runner-up similarity) over Wii functions without an address."""
        s = defaultdict(float)
        for k, v in self.P[a].items():
            for n, w in self.index.get(k, ()):
                s[n] += v * w
        top = sorted(((v, n) for n, v in s.items() if n not in known and self.d.size_ok(a, n)), reverse=True)[:5]
        top = sorted(((self.sim(a, n), n) for _, n in top), reverse=True)
        if not top:
            return None, 0, 0
        return top[0][1], top[0][0], top[1][0] if len(top) > 1 else 0


def place(d, names, keys, a, n):
    """Where Wii function n sits against a's nearest named neighbours: between them, in both
    their files, in one of them, or elsewhere. Says how far to trust evidence that ignores it."""
    i = bisect.bisect_left(keys, a)
    near = [next((names[k] for k in side if names[k] in d.wii), None) for side in (keys[:i][:-4:-1], keys[i:i + 3])]
    home = [x for x in near if x and d.wii[x]['file'] == d.wii[n]['file']]
    if len(home) == 2:
        return 'between' if d.wii_pos[near[0]] < d.wii_pos.get(n, -1) < d.wii_pos[near[1]] else 'file'
    return 'edge' if home else 'elsewhere'


def rising(pairs):
    """Longest run of (a, b) pairs, sorted by a, whose b also rises."""
    tails, idx, prev = [], [], [None] * len(pairs)
    for n, (_, w) in enumerate(pairs):
        i = bisect.bisect_left(tails, w)
        tails[i:i + 1] = [w]
        idx[i:i + 1] = [n]
        prev[n] = idx[i - 1] if i else None
    out, n = [], idx[-1] if idx else None
    while n is not None:
        out.append(pairs[n])
        n = prev[n]
    return out[::-1]


def local_evidence(d, names, known, bodies):
    """{ps2: (wii, similarity, runner-up)}: the functions between two named neighbours lined up
    by how alike they are, where their counts differ (the PS2 build inlined some)."""
    per_file = defaultdict(list)
    for a, n in names.items():
        if a in d.pos and n in d.wii_pos and a not in d.trivial:
            per_file[d.wii[n]['file']].append((d.pos[a], d.wii_pos[n]))
    got = {}
    for chain in per_file.values():
        chain = rising(sorted(chain))
        for (p0, w0), (p1, w1) in zip(chain, chain[1:]):
            xs = [x for x in d.order[p0 + 1:p1] if x not in names and d.ps2[x]['size'] > 16]
            ys = [y for y in d.wii_order[w0 + 1:w1] if y not in known]
            if not xs or not ys or len(xs) > 60 or len(ys) > 150:
                continue
            sim = [[bodies.sim(x, y) for y in ys] for x in xs]
            gain = [[s + .2 * math.exp(-abs(math.log((d.ps2[x]['size'] + 8) / (d.wii[y]['size'] + 8)))) - .3
                     for s, y in zip(row, ys)] for x, row in zip(xs, sim)]
            t = [[0.0] * (len(ys) + 1) for _ in range(len(xs) + 1)]
            for i in range(len(xs) - 1, -1, -1):
                for j in range(len(ys) - 1, -1, -1):
                    t[i][j] = max(t[i + 1][j], t[i][j + 1], t[i + 1][j + 1] + gain[i][j])
            i = j = 0
            while i < len(xs) and j < len(ys):
                if t[i][j] == t[i + 1][j]:
                    i += 1
                elif t[i][j] == t[i][j + 1]:
                    j += 1
                else:
                    s = sim[i][j]
                    rival = max([v for k, v in enumerate(sim[i]) if k != j] +
                                [sim[k][j] for k in range(len(xs)) if k != i] + [0])
                    got[xs[i]] = (ys[j], s, rival)
                    i, j = i + 1, j + 1
    return got


def collect(d, names, known, strings, only=None):
    """{ps2: {wii: evidence dict}}, every kind side by side."""
    calls = calls_evidence(d, names, known)
    order = order_evidence(d, names, known)
    vtab = vtable_evidence(d, names, known)
    bodies = Bodies(d, names, strings)
    body = {}
    for a in sorted(only if only is not None else d.ps2):
        if a not in names and d.ps2[a]['size'] > 16 and bodies.weight[a] >= 3:
            body[a] = bodies.best(a, known)
    claim = defaultdict(float)
    for a, (n, s, _) in body.items():
        if n:
            claim[n] = max(claim[n], s)
    local = local_evidence(d, names, known, bodies)
    out, keys = {}, sorted(names)
    for a in sorted(set(calls) | set(order) | set(vtab) | set(body) | set(local)):
        if a in names or only is not None and a not in only:
            continue
        ev = defaultdict(dict)
        for n, who in calls.get(a, {}).items():
            ev[n]['calls'] = len(who)
        if a in order:
            ev[order[a]]['order'] = 1
        if a in vtab:
            ev[vtab[a]]['vtable'] = 1
        n, s, second = body.get(a, (None, 0, 0))
        if n and s >= claim[n]:
            ev[n]['body'] = (s, second)
        if a in local:
            ev[local[a][0]]['local'] = local[a][1:]
        for n in ev:
            ev[n]['sim'] = bodies.sim(a, n)
            ev[n]['size'] = d.ps2[a]['size'] / max(4, d.wii[n]['size'])
            ev[n]['place'] = place(d, names, keys, a, n)
            ev[n]['tokens'] = bodies.weight[a]
            ev[n]['clash'] = d.string_clash(a, n, strings)
        out[a] = dict(ev)
    return out


def decide(evidence):
    """{ps2: (wii, tier)} from collect()'s output. Tiers are in TIERS, most trusted first.

    body is weak on its own and often points at a sibling or an inlined wrapper, so it never
    vetoes the others; neither does a call position that several functions dispute."""
    pick = {}
    for a, ev in evidence.items():
        strong = {}
        for n, e in ev.items():
            if not .2 <= e['size'] <= 5 or e['clash']:
                continue
            local = 'local' in e and e['local'][0] >= .3
            body = 'body' in e and e['body'][0] >= .3
            lone_call = 'calls' in e and sum('calls' in v for v in ev.values()) == 1
            kinds = ('vtable' in e) + ('order' in e) + ('local' in e) + ('calls' in e)
            close = .4 <= e['size'] <= 2.5
            if kinds >= 2 or kinds and body and ('vtable' in e or 'order' in e or local):
                strong[n] = 'agree'
            elif 'vtable' in e:
                strong[n] = 'slot'
            elif 'order' in e and .3 <= e['size'] <= 2.5 and (e['sim'] >= .1 or e['tokens'] < 4):
                strong[n] = 'between'
            elif local and close and e['local'][0] - e['local'][1] >= .05:
                strong[n] = 'local'
            elif lone_call and close and e['place'] != 'elsewhere' and ('body' in e and e['body'][0] >= .5 and e['body'][0] - e['body'][1] >= .15
                                          or 'body' not in e and e['sim'] >= .5):
                strong[n] = 'calls'
            elif 'body' in e and close and e['place'] == 'between' and e['body'][0] >= .5 and e['body'][0] - e['body'][1] >= .15:
                strong[n] = 'alike'
        if not strong:
            continue
        ranked = sorted(strong.items(), key=lambda kv: TIERS.index(kv[1]))
        n, tier = ranked[0]
        veto = {t for _, t in ranked[1:]}
        if tier == 'agree' and veto & {'agree', 'slot'} or tier != 'agree' and veto - ({'alike'} if tier in ('slot', 'between') else set()):
            continue
        # a lone kind must not be argued with by the calls or the neighbours either
        if tier in ('between', 'local', 'alike') and any(
                m != n and ('calls' in e and e['calls'] > 1 or 'local' in e and e['local'][0] >= .3) for m, e in ev.items()):
            continue
        pick[a] = (n, tier)
    best = {}
    for a, (n, tier) in pick.items():
        best.setdefault(n, []).append((TIERS.index(tier), a))
    out = {}
    for n, who in best.items():
        who.sort()
        if len(who) == 1 or who[0][0] < who[1][0]:
            out[who[0][1]] = pick[who[0][1]]
    return out


TIERS = ['agree', 'slot', 'between', 'local', 'calls', 'alike']


def spread(d, names, known, strings, closed, rounds=4):
    """Repeat collect and decide, each round's names helping the next. closed: addresses that
    already have a name, even one with no Wii counterpart. {ps2: (wii, tier, round)}"""
    names, known, got = dict(names), set(known), {}
    for r in range(1, rounds + 1):
        new = {a: v for a, v in decide(collect(d, names, known, strings)).items() if a not in closed}
        if not new:
            break
        for a, (n, tier) in new.items():
            got[a] = (n, tier, r)
            names[a] = n
            known.add(n)
    return got


def load(features, strings_json, symbols, names_csv):
    d = Data(features)
    with open(strings_json, encoding='utf-8') as fh:
        strings = {n: f['strings'] for n, f in json.load(fh).items()}
    finder = mangle.WiiNames(d.wii)
    proven, ps2_only = {}, {}
    for line in open(symbols, encoding='utf-8'):
        p = line.split('#')[0].split()
        a = '%08X' % int(p[0], 16) if len(p) == 2 else None
        if a in d.ps2:
            # this repo's name for an inline function's out-of-line copy
            n = finder.find(p[1].replace('OutOfLine', ''))[0]
            if n:
                proven[a] = n
            else:
                ps2_only.setdefault(a, p[1])
    for a in proven:
        ps2_only.pop(a, None)
    with open(names_csv, encoding='utf-8') as fh:
        rows = list(csv.DictReader(fh))
    return d, strings, proven, ps2_only, rows


def holdout(d, strings, proven, ps2_only, rows, folds, seed=9):
    listed = {r['ps2_addr']: r['wii_symbol'] for r in rows if r['confidence'] in ACCEPTED and r['wii_symbol'] in d.wii}
    truth = dict(proven)
    # functions the Wii build doesn't have: any name is wrong. Templates are left out, since
    # the Wii may have them under a spelling mangle.py can't compare.
    truth.update({a: '' for a, s in ps2_only.items() if not re.search(r't\d|^__|H1Z', s) and mangle.gcc(s)[0]})
    test = sorted(a for a in truth if a not in d.trivial)
    random.Random(seed).shuffle(test)
    tally = defaultdict(lambda: [0, 0, 0, 0])
    misses = []
    for f in range(abs(folds)):
        hidden = set(test[f::folds] if folds > 0 else [a for i, a in enumerate(test) if i % -folds != f])
        names = {a: n for a, n in listed.items() if a not in truth}
        names.update({a: n for a, n in proven.items() if a not in hidden})
        got = spread(d, names, set(names.values()), strings,
                     set(names) | {a for a in ps2_only if a not in hidden})
        for a in hidden & set(got):
            n, tier, r = got[a]
            right = truth[a] == n
            fresh = listed.get(a) != truth[a]
            for key in (tier, 'round %d' % r, 'total'):
                t = tally[key]
                t[0] += right
                t[1] += 1
                t[2] += right and fresh
                t[3] += fresh
            if not right:
                misses.append((tier, r, a, truth[a] or '(PS2 only) ' + ps2_only[a], n))
    print('%d proven, %d tested%s; "new" = the list did not already say so'
          % (len(proven), len(test), '' if folds > 0 else ', each with %d%% of the others hidden too' % (100 + 100 // folds)))
    for key in TIERS + ['round %d' % r for r in range(1, 9)] + ['total']:
        if key in tally:
            a, b, c, e = tally[key]
            print('  %-8s %4d of %4d right %5.1f%%   new %4d of %4d %5.1f%%'
                  % (key, a, b, 100 * a / b, c, e, 100 * c / max(1, e)))
    return misses


def header_slots(path, d, finder):
    """{ps2: wii} from `verify_vtables.py -v`: virtual functions a header in src/ declares,
    with the address their slot holds in the game but no line in symbols.txt."""
    got = defaultdict(set)
    for line in open(path, encoding='utf-8'):
        m = re.match(r'\s+unchecked slot\s+\d+\s+game 0x(\w{8})\s+(\S+)', line)
        if m:
            got[m.group(1)].add(m.group(2))
    # an address under two names is the game's pure-virtual handler
    found = {a: finder.find(next(iter(s)))[0] for a, s in got.items() if len(s) == 1}
    return {a: n for a, n in found.items() if n and a in d.ps2}


def seeds(d, proven, ps2_only, rows, headers, rejected):
    """The names to spread out from, best evidence first; one address per Wii name."""
    names = dict(proven)
    taken = set(names.values())
    for a, n in list(headers.items()) + [(r['ps2_addr'], r['wii_symbol']) for r in rows if r['confidence'] in ACCEPTED]:
        if a in d.ps2 and n in d.wii and a not in names and a not in ps2_only and n not in taken and (a, n) not in rejected:
            names[a] = n
            taken.add(n)
    return names


def merge(d, proven, ps2_only, rows, headers, rejected, got, log):
    """The published rows: every proven name, the old rows that still stand, and the new ones."""
    def row(a, n, tier):
        return {'ps2_addr': a, 'name': mangle.pretty(n), 'wii_symbol': n, 'wii_file': d.wii[n]['file'],
                'confidence': tier, 'shared': 0, 'jaccard': 0, 'score': 0, 'runner_up': 0,
                'ps2_size': d.ps2[a]['size'], 'wii_size': d.wii[n]['size']}

    for r in rows:   # a row on scraps before a function (see code_features.py) moves to it
        a = r['ps2_addr']
        if a not in d.ps2:
            r['ps2_addr'] = d.order[bisect.bisect(d.order, a)]
            log('move', a, r['confidence'], r['wii_symbol'], 'to ' + r['ps2_addr'])
    out, old = {}, {}
    home = {n: a for a, n in proven.items()}
    for r in rows:   # several rows for one address: the accepted one counts
        a = r['ps2_addr']
        if a not in old or r['confidence'] in ACCEPTED and old[a]['confidence'] not in ACCEPTED:
            old[a] = r
    claims = Counter(r['wii_symbol'] for r in old.values())
    for a, r in old.items():
        n, tier = r['wii_symbol'], r['confidence']
        new = proven.get(a) or headers.get(a) or got.get(a, (None,))[0]
        short = lambda x: re.sub(r'<.*|t\d.*|__.*', '', x)
        if a in ps2_only:
            if short(ps2_only[a]) == short(n) and tier in ACCEPTED:
                out[a] = r   # the same template, spelled two ways
            else:
                log('remove', a, tier, n, 'symbols.txt has ' + ps2_only[a])
        elif new == n:
            out[a] = r if tier in ACCEPTED else row(a, n, '?')
        elif new:
            log('correct', a, tier, n, new)
        elif (a, n) in rejected:
            log('remove', a, tier, n, rejected[a, n])
        elif home.get(n, a) != a:
            log('remove', a, tier, n, 'proven at ' + home[n])
        elif tier not in ACCEPTED and (n in set(headers.values()) or any(v[0] == n for v in got.values())):
            log('remove', a, tier, n, 'named elsewhere')
        elif tier not in ACCEPTED and claims[n] >= 3:
            log('remove', a, tier, n, 'a guess on %d addresses' % claims[n])
        else:
            out[a] = r
    for a, n in proven.items():
        if a not in out or out[a]['confidence'] == '?':
            out[a] = row(a, n, 'proven')
    for a, n in headers.items():
        if a not in proven and (a not in out or out[a]['confidence'] == '?'):
            out[a] = row(a, n, 'header')
    for a, (n, tier, _) in got.items():
        if a not in out or out[a]['confidence'] == '?':
            out[a] = row(a, n, tier)
    for a, r in out.items():
        if a in d.ps2:   # Ghidra cuts some functions in two after a switch
            r['ps2_size'] = d.ps2[a]['size']
    order = ('proven', 'high', 'medium', 'vtable', 'vtorder', 'vtctor', 'matched', 'header', *TIERS,
             'propagated', 'order', 'review', 'low')
    return sorted(out.values(), key=lambda r: (order.index(r['confidence']), r['ps2_addr']))


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('features')
    ap.add_argument('wii_funcs', help='wii_refs.py output, for the strings')
    ap.add_argument('symbols')
    ap.add_argument('names', help='pkg/castaway_ps2_names.csv')
    ap.add_argument('--vtcheck', help='output of verify_vtables.py -v')
    ap.add_argument('--rejected', help='names found to be wrong (pkg/tools/rejected_names.csv)')
    ap.add_argument('--holdout', type=int, metavar='N', help='measure: hide 1/N at a time; -N hides all but 1/N')
    ap.add_argument('--misses', action='store_true', help='with --holdout, list the wrong names')
    ap.add_argument('--out', help='write the new names, with their round, as CSV')
    ap.add_argument('--publish', metavar='PREFIX', help='write PREFIX.csv and PREFIX_ghidra.txt')
    args = ap.parse_args()
    d, strings, proven, ps2_only, rows = load(args.features, args.wii_funcs, args.symbols, args.names)
    if args.holdout:
        misses = holdout(d, strings, proven, ps2_only, rows, args.holdout)
        if args.misses:
            for m in sorted(misses, key=lambda m: (TIERS.index(m[0]), m[1:])):
                print('   ', *m)
        return
    headers = header_slots(args.vtcheck, d, mangle.WiiNames(d.wii)) if args.vtcheck else {}
    headers = {a: n for a, n in headers.items() if a not in proven and a not in ps2_only}
    rejected = {}
    if args.rejected:
        with open(args.rejected, encoding='utf-8') as fh:
            rejected = {(r['ps2_addr'], r['wii_symbol']): r['why'] for r in csv.DictReader(fh)}
    names = seeds(d, proven, ps2_only, rows, headers, rejected)
    got = spread(d, names, set(names.values()), strings, set(names) | set(ps2_only))
    got = {a: v for a, v in got.items() if (a, v[0]) not in rejected}
    print(len(names), 'seeds,', len(got), 'new names', dict(Counter(t for _, t, _ in got.values())))
    if args.out:
        with open(args.out, 'w', newline='') as fh:
            w = csv.writer(fh)
            w.writerow(['ps2_addr', 'wii_symbol', 'tier', 'round', 'ps2_size', 'wii_size', 'wii_file'])
            for a in sorted(got):
                n, tier, r = got[a]
                w.writerow([a, n, tier, r, d.ps2[a]['size'], d.wii[n]['size'], d.wii[n]['file']])
    if args.publish:
        final = merge(d, proven, ps2_only, rows, headers, rejected, got, lambda *x: print('  ', *x))
        with open(args.publish + '.csv', 'w', newline='', encoding='utf-8') as fh:
            w = csv.DictWriter(fh, fieldnames=list(rows[0]), lineterminator='\n')
            w.writeheader()
            w.writerows(final)
        used = set()
        with open(args.publish + '_ghidra.txt', 'w', newline='\n', encoding='utf-8') as fh:
            for r in final:
                if r['confidence'] not in ('low', 'review') and r['wii_symbol'] not in used:
                    used.add(r['wii_symbol'])
                    fh.write('%s %s %s %s\n' % (r['ps2_addr'], r['confidence'], r['name'].replace(' ', ''), r['wii_symbol']))
        print(len(final), 'rows', dict(Counter(r['confidence'] for r in final)), len(used), 'for Ghidra')


if __name__ == '__main__':
    main()
