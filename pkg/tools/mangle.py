"""Match GCC 2.95 mangled names (config/symbols.txt) with CodeWarrior ones (the Wii build).

The two schemes write a class and its parameters nearly the same way, so names are compared
by class, member and parameter list. Constructors, destructors, const and repeated
parameters (T1, N21) are spelled differently and are normalized here.
"""
import re
from collections import defaultdict
from difflib import SequenceMatcher


def _class(s):
    """Read a class name at the start of s: (tuple of names, rest) or None."""
    m = re.match(r'Q(\d)_?', s)
    count, rest = (int(m.group(1)), s[m.end():]) if m else (1, s)
    out = []
    for _ in range(count):
        m = re.match(r'\d+', rest)
        if not m or not 0 < int(m.group()) <= len(rest) - m.end():
            return None
        n = int(m.group())
        out.append(rest[m.end():m.end() + n])
        rest = rest[m.end() + n:]
    return tuple(out), rest


def _params(s):
    """Split a parameter list into types, expanding GCC's T and N back-references."""
    out, i = [], 0
    while i < len(s):
        m = re.match(r'T(\d)', s[i:])
        if m:
            out.append(('T', int(m.group(1))))
            i += 2
            continue
        m = re.match(r'N(\d)(\d)', s[i:])
        if m:
            out += [('T', int(m.group(2)))] * int(m.group(1))
            i += 3
            continue
        j = i
        while j < len(s) and s[j] in 'PRCVUSG':
            j += 1
        c = _class(s[j:]) if j < len(s) and (s[j].isdigit() or s[j] == 'Q') else None
        k = len(s) - len(c[1]) if c else j + 1
        if j < len(s) and s[j] in 'AFM':   # arrays, function and member pointers: keep whole
            k = len(s)
        out.append(s[i:k].replace('G', ''))
        i = k
    return out


def _split(name):
    """(class tuple, member, const, parameter string) of a mangled name, or None."""
    if name.startswith('_$_'):
        c = _class(name[3:])
        return (c[0], '~', False, '') if c and not c[1] else None
    if name.startswith('__') and len(name) > 2 and (name[2].isdigit() or name[2] == 'Q'):
        c = _class(name[2:])
        return (c[0], '', False, c[1]) if c else None
    i = name.find('__', 1)
    while i > 0:
        member, rest = name[:i], name[i + 2:]
        while rest.startswith('_') and not rest.startswith('__'):   # a member ending in _
            member, rest = member + '_', rest[1:]
        m = re.match(r'(C?)(?=[Q\d])', rest)
        c = _class(rest[m.end():]) if m else None
        if c:
            return c[0], member, bool(m.group(1)), c[1]
        if rest.startswith('F'):
            return (), member, False, rest[1:]
        i = name.find('__', i + 1)
    return None


def gcc(name):
    """(class, member, const, [parameters]) of a GCC 2.95 name."""
    p = _split(name)
    if not p:
        return (), name, False, None
    cls, member, const, params = p
    types = _params(params)
    # a method's implicit first parameter is its class, so T1 there is the first written one
    flat = []
    for t in types:
        if isinstance(t, tuple):
            n = t[1] if not cls else t[1] - 1
            flat.append(flat[n] if 0 <= n < len(flat) else '?')
        else:
            flat.append(t)
    return cls, member, const, [t for t in flat if t != 'v']


def wii(name):
    """(class, member, const, [parameters]) of a CodeWarrior name."""
    m = re.match(r'^__(ct|dt)__(.*)$', name)
    if m:
        c = _class(m.group(2))
        if c:
            return c[0], '~' if m.group(1) == 'dt' else '', False, [
                t for t in _params(c[1].lstrip('C')[1:]) if t not in ('v', 'i' if m.group(1) == 'dt' else 'v')]
    p = _split(name)
    if not p:
        return (), name, False, None
    cls, member, const, params = p
    if cls:
        const = params.startswith('C')
        params = params[1 if const else 0:]
        params = params[1:] if params.startswith('F') else params
    return cls, member, const, [t for t in _params(params) if t != 'v']


def pretty(name):
    cls, member, _, _ = wii(name)
    cls = tuple(c.replace('@unnamed@', 'anon_').replace('@', '_') for c in cls)
    member = {'': cls[-1] if cls else '', '~': '~' + cls[-1] if cls else '~'}.get(member, member)
    return '::'.join(cls + (member,))


class WiiNames:
    """Finds the Wii symbol for a GCC 2.95 name."""

    def __init__(self, symbols):
        self.by = defaultdict(list)
        for s in symbols:
            if '<' in s:
                continue
            cls, member, const, params = wii(s)
            self.by[cls, member].append((s, const, params))

    def find(self, name):
        """(Wii symbol or None, reason it's None)."""
        cls, member, const, params = gcc(name)
        hits = self.by.get((cls, member), [])
        if not hits:
            return None, 'no Wii function of that class and name'
        if len(hits) == 1:
            return hits[0][0], ''
        text = lambda p: ','.join(p or [])
        ranked = sorted(((params == p and 3 or len(params or []) == len(p or []) and
                          1 + SequenceMatcher(None, text(params), text(p)).ratio()) + (c == const) * .5, s)
                        for s, c, p in hits)
        if ranked[-1][0] < 1 or ranked[-1][0] == ranked[-2][0]:
            return None, 'several Wii overloads, none closest'
        return ranked[-1][1], ''
