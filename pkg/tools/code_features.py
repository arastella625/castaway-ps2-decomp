#!/usr/bin/env python3
"""Extract comparable evidence from every function of the PS2 and Wii builds, for propagate.py.

For each function: its size, the calls it makes in order, the strings it uses, and a bag of
tokens that survive a change of processor: structure offsets in loads and stores, and
constants. Both builds come from one source, so a function keeps most of them.

Usage: code_features.py <SLUS elf> <ts2c dir> <function list .csv or .json> <symbols.txt> <out.json>
The function list is ExportGhidraFunctions.java's CSV or ps2_refs.py's JSON. The output holds
game strings: keep it outside the repo. Standard library only; run with python -I.
"""
import csv, json, os, re, struct, sys
from collections import Counter


def sections(data):
    shoff, = struct.unpack_from('<I', data, 0x20)
    entsize, count, names = struct.unpack_from('<HHH', data, 0x2E)
    heads = [struct.unpack_from('<10I', data, shoff + i * entsize) for i in range(count)]
    out = {}
    for h in heads:
        at = heads[names][4] + h[0]
        out[data[at:data.index(b'\0', at)].decode()] = (h[3], data[h[4]:h[4] + h[5]] if h[1] != 8 else b'')
    return out


LOADS = set(range(0x20, 0x30)) | {0x1E, 0x1F, 0x31, 0x36, 0x37, 0x39, 0x3E, 0x3F}


def ps2_features(elf, funcs_path, symbols):
    with open(elf, 'rb') as fh:
        secs = sections(fh.read())
    base, text = secs['.text']
    words = struct.unpack('<%dI' % (len(text) // 4), text[:len(text) // 4 * 4])
    end = base + len(words) * 4
    string_at = {}
    tables = []
    for name in ('.rodata', '.data'):
        at, d = secs[name]
        for m in re.finditer(rb'[\x09\x0a\x20-\x7e]{4,}\x00', d):
            string_at[at + m.start()] = m.group()[:-1].decode('latin-1')
        w = struct.unpack('<%dI' % (len(d) // 4), d[:len(d) // 4 * 4])
        slot = lambda i: i + 1 < len(w) and w[i] == 0 and base <= w[i + 1] < end and w[i + 1] % 4 == 0
        i = 0
        while i < len(w):
            if not slot(i):
                i += 1
                continue
            j, run = i, []
            while slot(j):
                run.append(w[j + 1])
                j += 2
            if len(run) >= 2:
                tables.append([at + i * 4, run])
            i = j

    if funcs_path.endswith('.json'):
        listed = {int(a, 16) for a in json.load(open(funcs_path))}
    else:
        listed = {int(r['start'], 16) for r in csv.DictReader(open(funcs_path, newline=''))}
    starts = {w for _, run in tables for w in run}
    starts |= {(w & 0x3FFFFFF) << 2 for w in words if w >> 26 == 3}
    for line in open(symbols, encoding='utf-8'):
        p = line.split('#')[0].split()
        if len(p) == 2:
            starts.add(int(p[0], 16))
    # Between functions the linker left scraps of dropped ones, "addiu sp,sp,N; nop". A start
    # only the list knows of is moved past them, or dropped if nothing follows.
    for a in listed - starts:
        while base <= a < end and a not in starts:
            w = words[(a - base) // 4]
            if w and (w >> 16 != 0x27BD or w & 0x8000):
                break
            a += 4
        starts.add(a)
    starts = sorted(a for a in starts if base <= a < end and a % 4 == 0)

    out = {}
    for a, b in zip(starts, starts[1:] + [end]):
        code = list(words[(a - base) // 4:(b - base) // 4])
        while code and code[-1] == 0:
            code.pop()
        hi, tokens, calls, strings = {}, Counter(), [], []
        for w in code:
            op, rs, rt, rd, imm = w >> 26, w >> 21 & 31, w >> 16 & 31, w >> 11 & 31, w & 0xFFFF
            simm = imm - 0x10000 if imm & 0x8000 else imm
            if op == 3:
                calls.append((w & 0x3FFFFFF) << 2)
            elif op == 0x0F:
                hi[rt] = imm << 16
                if not 0x10 <= imm < 0x60:
                    tokens['w%x' % (imm << 16)] += 1
            elif op in (9, 0x0D, 0x19) and rs in hi:
                v = (hi[rs] | imm if op == 0x0D else hi[rs] + simm) & 0xFFFFFFFF
                if v in string_at and string_at[v] not in strings:
                    strings.append(string_at[v])
                elif op == 0x0D:
                    tokens['w%x' % v] += 1
                if rt != rs:
                    hi.pop(rt, None)
            elif op in (9, 0x0D, 0x19, 0x0A, 0x0B, 0x0C):
                if rs != 29 and rt != 29 and not -4 <= simm <= 4:
                    tokens['k%x' % (imm if op in (0x0C, 0x0D) else simm)] += 1
                hi.pop(rt, None)
            elif op in LOADS:
                if rs != 29 and rs not in hi and rs != 28:
                    tokens['o%x' % simm] += 1
                if op < 0x28:
                    hi.pop(rt, None)
            elif op == 0:
                hi.pop(rd, None)
        out['%08X' % a] = {'size': len(code) * 4, 'calls': ['%08X' % c for c in calls],
                           'strings': strings, 'tokens': dict(tokens),
                           'code': struct.pack('<%dI' % len(code), *(
                               [w & 0xFC000000 if w >> 26 == 3 else w for w in code])).hex() if len(code) <= 16 else ''}
    return out, [['%08X' % at, ['%08X' % p for p in run]] for at, run in tables]


SEC = re.compile(r'^\.section\s+([\w.]+)')
FUNC = re.compile(r'^"([^"]+)":\s*$|^([A-Za-z_][\w$@.<>]*):\s*$')
INSN = re.compile(r'^/\* ([0-9A-F]{8}) [0-9A-F]{8}  ([0-9A-F ]{11}) \*/\s+(\S+)\s*(.*)$')
MEM = re.compile(r'^\w+, (-?0x[0-9a-f]+|-?\d+)\((r\d+)\)$')
SMALL = re.compile(r'"?([\w@$]+)"?@sda21|"?([\w@$]+)"?-_SDA2_BASE_')


def unescape(s):
    try:
        return s.encode('latin-1').decode('unicode_escape')
    except (UnicodeDecodeError, UnicodeEncodeError):
        return s


def wii_features(ts2c):
    asm = os.path.join(ts2c, 'asm')
    files = sorted(os.path.join(root, f) for root, _, fs in os.walk(asm) for f in fs if f.endswith('.s'))
    floats, vtables, sizes = {}, {}, {}
    for path in files:   # constants and vtables
        cur = label = None
        for line in open(path, encoding='latin-1'):
            m = re.match(r'^"?([^"\s:]+)"?:\s*$', line)
            if m:
                label = m.group(1)
                cur = label if label.startswith('__vt__') else None
                if cur:
                    vtables[cur] = []
                continue
            m = re.match(r'^\s+\.(4byte|float)\s+(.*?)\s*(?:;?#.*)?$', line)
            if m:
                if cur:
                    vtables[cur].append(m.group(2).strip('"'))
                if label and label not in floats:
                    try:
                        floats[label] = (struct.unpack('>I', struct.pack('>f', float(m.group(2))))[0]
                                         if m.group(1) == 'float' else int(m.group(2), 0))
                    except (ValueError, OverflowError):
                        floats[label] = None
            elif line.strip() and not line.strip().startswith('#'):
                cur = label = None
    funcs, dup = {}, set()
    for path in files:
        sec = cur = None
        rel = os.path.relpath(path, asm).replace('/', '\\')
        for line in open(path, encoding='latin-1'):
            m = SEC.match(line)
            if m:
                sec, cur = m.group(1), None
                continue
            if sec != '.text':
                continue
            m = FUNC.match(line)
            if m:
                name = m.group(1) or m.group(2)
                if not name.startswith('lbl_'):
                    if name in funcs:
                        dup.add(name)
                    cur = funcs[name] = {'file': rel, 'addr': None, 'size': 0, 'calls': [], 'tokens': Counter()}
                continue
            m = INSN.match(line)
            if not m or cur is None:
                continue
            addr, _, mn, ops = m.groups()
            ops = ops.strip()
            if cur['addr'] is None:
                cur['addr'] = addr
            cur['size'] += 4
            t = cur['tokens']
            if mn == 'bl':
                cur['calls'].append(ops.strip('"'))
            elif mn == 'lis':
                m = re.match(r'^\w+, (-?0x[0-9a-fA-F]+|-?\d+)$', ops)
                if m:
                    t['w%x' % ((int(m.group(1), 0) & 0xFFFF) << 16)] += 1
            elif mn in ('li', 'cmpwi', 'cmplwi', 'addi', 'subi', 'mulli', 'ori', 'andi.'):
                p = ops.split(', ')
                try:
                    v = int(p[-1], 0)
                except ValueError:
                    continue
                if mn in ('addi', 'subi') and (p[0] in ('r1', 'r11') or p[1] in ('r1', 'r2', 'r13')):
                    continue
                if not -4 <= v <= 4:
                    t['k%x' % (-v if mn == 'subi' else v)] += 1
            else:
                m = MEM.match(ops)
                if m:
                    if m.group(2) not in ('r1', 'r2', 'r13', 'r11'):
                        t['o%x' % int(m.group(1), 0)] += 1
                elif mn in ('lfs', 'lwz'):
                    m = SMALL.search(ops)
                    v = floats.get(m.group(1) or m.group(2)) if m else None
                    if v:
                        t['w%x' % v] += 1
    for f in funcs.values():
        f['tokens'] = dict(f['tokens'])
    return funcs, vtables, sorted(dup)


def main():
    elf, ts2c, funcs, symbols, out = sys.argv[1:6]
    ps2, tables = ps2_features(elf, funcs, symbols)
    wii, vtables, dup = wii_features(ts2c)
    order = {}
    for line in open(os.path.join(ts2c, 'symbols.txt'), encoding='latin-1'):
        p = line.split()
        if len(p) >= 8 and p[-1] in vtables:
            order[p[-1]] = int(p[1], 16)
    json.dump({'ps2': ps2, 'ps2_tables': tables, 'wii': wii, 'wii_tables': vtables,
               'wii_table_addr': order, 'wii_duplicates': dup}, open(out, 'w'))
    print('ps2 functions', len(ps2), 'tables', len(tables), '| wii functions', len(wii),
          'vtables', len(vtables), 'duplicate names', len(dup))


if __name__ == '__main__':
    main()
