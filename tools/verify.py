#!/usr/bin/env python3
"""Build the decompiled sources with the game's compiler and compare them with the game.

Usage: verify.py --compilers <dir> --slus <SLUS_216.64> [-D NAME] [-v] [source.cpp ...]

Every function compiled from src/ must be listed in config/symbols.txt and must be
byte-identical to the game at its listed address. Exit status is 0 only when that holds.

A full run also warns about lost functions: ones that matched in this checkout before and that
nothing in src/ compiles any more. Such a function fails nothing by itself. The list is
build/matched.txt; delete it to start again. The warning doesn't change the exit status.

Run it in WSL. The compiler is an old proprietary Windows binary, so it runs under Wine
inside a network namespace with no interfaces; the script re-executes itself under
`unshare -rn` when it finds a network. It uses the standard library only, so nothing
third-party runs next to the compiler.
"""
import argparse
import hashlib
import os
import re
import socket
import struct
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from typing import NamedTuple

import asm_filter
import line_labels
import local_statics

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / 'src'
BUILD = ROOT / 'build'
SYMBOLS = ROOT / 'config' / 'symbols.txt'
MATCHED = BUILD / 'matched.txt'  # every function a full run here has seen match
TARGET_SHA1 = ROOT / 'pkg' / 'target.sha1'

COMPILER = 'ee-gcc2.95.3-136'
TOOL_DIR = 'lib/gcc-lib/ee/2.95.3'
CPPFLAGS = ['-lang-c++', '-nostdinc', '-Isrc']
# -fno-exceptions: the game has no cleanup code around calls made while a temporary is alive
# (SimBodyPart::GetIconTextureID), which the compiler adds when exceptions are on.
CFLAGS = ['-quiet', '-O2', '-G0', '-fno-rtti', '-fno-exceptions']
# SN's own assembler, not the GNU as that ships beside it. The two differ where the game's
# code shows it: SN's puts a nop after mtc1, GNU's never does (CasSimDescription::ApplyDamage).
# It takes few options: -EL, -mips3 and -mcpu make this build crash while reporting them.
ASSEMBLER = 'Ps2EeAs.exe'
ASFLAGS = ['-G0']


class Tools(NamedTuple):
    """How one part of the game was compiled and assembled."""
    cflags: list
    assembler: str
    asflags: list
    pad_loops: bool  # run asm_filter.py, which stands in for the game's own SN assembler
    line_labels: bool  # give the assembler the labels that -g adds (line_labels.py)

    @property
    def key(self):
        """Everything that decides what an object file holds, for the build cache."""
        return (CPPFLAGS + self.cflags + [self.assembler] + self.asflags
                + (['asm_filter ' + asm_filter.VERSION] if self.pad_loops else [])
                + (['line_labels ' + line_labels.VERSION] if self.line_labels else [])
                + ['local_statics ' + local_statics.VERSION])


# The game was compiled with debug information and stripped afterwards. It shows in the nops before
# div.s and sqrt.s, which SN's assembler counts from the last label: with -g there is one at every
# source line. So the line a division starts on matters. See "Float division" in HANDOFF.md.
GAME = Tools(CFLAGS, ASSEMBLER, ASFLAGS, True, True)
# The Apt library came to the game built with other tools. Its code (0x358000 to about 0x3BA000)
# never has a nop after mtc1 and pads short loops to seven instructions, both of which GNU as does
# by itself, and it was compiled with two more VU0 registers in use. The option's name is inferred:
# another with the same effect would look the same. See "Apt" in HANDOFF.md.
APT = Tools(CFLAGS + ['-mvu0-use-vf0-vf31'], 'as.exe', ASFLAGS, False, False)
APT_SOURCE = re.compile(r'(_?Apt\w*|DogmaAllocator|EAString\w*)\.cpp')  # directly under src/ only
TOOL_TIMEOUT = 120  # seconds; a hung Wine process must not hang the build
LOST_SHOWN = 20  # lost functions named in the output
JOBS = min(8, os.cpu_count() or 1)  # source files compiled at once
INCLUDE = re.compile(r'^\s*#\s*include\s+"([^"]+)"', re.M)

SANDBOX_MARK = 'CASTAWAY_SANDBOXED'

SHT_SYMTAB, SHT_RELA, SHT_REL = 2, 4, 9
STT_FUNC = 2
R_MIPS_32, R_MIPS_26 = 2, 4
# Bits of an instruction word that the linker fills in. Anything not listed is a 16-bit field.
RELOC_MASK = {R_MIPS_32: 0xFFFFFFFF, R_MIPS_26: 0x03FFFFFF}
RELOC_MASK_DEFAULT = 0x0000FFFF


class VerifyError(Exception):
    """A problem the user has to fix: bad input, failed build, missing file."""


class Elf32:
    """The few parts of a little-endian ELF32 file this script needs."""

    def __init__(self, path):
        self.data = Path(path).read_bytes()
        if self.data[:6] != b'\x7fELF\x01\x01':
            raise VerifyError('%s is not a little-endian ELF32 file' % path)
        shoff, = struct.unpack_from('<I', self.data, 0x20)
        shentsize, shnum, shstrndx = struct.unpack_from('<HHH', self.data, 0x2E)
        fields = ('name', 'type', 'flags', 'addr', 'offset', 'size', 'link', 'info', 'align', 'entsize')
        self.sections = [dict(zip(fields, struct.unpack_from('<10I', self.data, shoff + i * shentsize)))
                         for i in range(shnum)]
        names = self.sections[shstrndx]
        for s in self.sections:
            s['name'] = self._string(names, s['name'])

    def _string(self, table, offset):
        start = table['offset'] + offset
        return self.data[start:self.data.index(b'\0', start)].decode('latin-1')

    def section(self, name):
        for i, s in enumerate(self.sections):
            if s['name'] == name:
                return i, s
        raise VerifyError('no %s section' % name)

    def contents(self, s):
        return self.data[s['offset']:s['offset'] + s['size']]

    def symbols(self):
        """[(name, value, size, type, section index)] in symbol-table order."""
        out = []
        for s in self.sections:
            if s['type'] != SHT_SYMTAB:
                continue
            strings = self.sections[s['link']]
            for off in range(s['offset'], s['offset'] + s['size'], 16):
                name, value, size, info, _, shndx = struct.unpack_from('<IIIBBH', self.data, off)
                out.append((self._string(strings, name), value, size, info & 0xF, shndx))
        return out

    def relocations(self, target_index):
        """{offset: (type, symbol index)} for the section with this index."""
        out = {}
        for s in self.sections:
            if s['type'] not in (SHT_REL, SHT_RELA) or s['info'] != target_index:
                continue
            step = 8 if s['type'] == SHT_REL else 12
            for off in range(s['offset'], s['offset'] + s['size'], step):
                r_offset, r_info = struct.unpack_from('<II', self.data, off)
                out[r_offset] = (r_info & 0xFF, r_info >> 8)
        return out


def enter_sandbox():
    """Make sure there is no network before any proprietary binary runs."""
    # Ask the kernel, not /sys/class/net: sysfs keeps showing the namespace it was mounted in.
    interfaces = {name for _, name in socket.if_nameindex()} - {'lo'}
    if not interfaces:
        return
    if os.environ.get(SANDBOX_MARK):
        raise VerifyError('still see network interfaces %s inside the namespace' % sorted(interfaces))
    os.environ[SANDBOX_MARK] = '1'
    os.execvp('unshare', ['unshare', '-rn', sys.executable, *sys.argv])


def check_target(slus):
    want = TARGET_SHA1.read_text().split()[0]
    got = hashlib.sha1(Path(slus).read_bytes()).hexdigest()
    if got != want:
        raise VerifyError('%s has SHA-1 %s, expected %s: wrong build of the game' % (slus, got, want))


def load_symbols():
    """config/symbols.txt -> {mangled symbol: address}."""
    out = {}
    for n, line in enumerate(SYMBOLS.read_text().splitlines(), 1):
        parts = line.split('#')[0].split()
        if not parts:
            continue
        if len(parts) != 2:
            raise VerifyError('%s:%d: expected "<address> <symbol>"' % (SYMBOLS.name, n))
        address, symbol = int(parts[0], 16), parts[1]
        if symbol in out:
            raise VerifyError('%s:%d: %s is listed twice' % (SYMBOLS.name, n, symbol))
        out[symbol] = address
    return out


def run_tool(tool_dir, exe, args):
    env = dict(os.environ, WINEPREFIX=str(Path.home() / '.wine-ps2'), WINEDEBUG='-all', WINEARCH='win32')
    cmd = ['wine', str(tool_dir / exe), *args]
    try:
        p = subprocess.run(cmd, cwd=ROOT, env=env, capture_output=True, text=True,
                           errors='replace', timeout=TOOL_TIMEOUT)
    except subprocess.TimeoutExpired:
        raise VerifyError('%s timed out after %d s' % (exe, TOOL_TIMEOUT))
    if p.returncode != 0 or 'error' in p.stderr.lower():
        raise VerifyError('%s failed (exit %d):\n%s' % (exe, p.returncode, p.stderr.strip()))
    if p.stderr.strip():
        print(p.stderr.strip())


def source_key(source, flags):
    """Hash of everything that decides a source's object: itself, its headers and the flags."""
    seen, todo = {}, [source]
    while todo:
        path = todo.pop()
        if path in seen:
            continue
        seen[path] = path.read_bytes()
        for name in INCLUDE.findall(seen[path].decode('latin-1')):
            if (SRC / name).is_file():
                todo.append(SRC / name)
    digest = hashlib.sha1(repr((COMPILER, flags)).encode())
    for path in sorted(seen):
        digest.update(path.as_posix().encode())
        digest.update(seen[path])
    return digest.hexdigest()


def tools_for(source):
    """The tools that built this source file."""
    return APT if source.parent == SRC and APT_SOURCE.fullmatch(source.name) else GAME


def compile_source(tool_dir, ii, asm, tools, extra=()):
    """Compile preprocessed source to assembly, with a label at every source line if the tools ask for it."""
    r = lambda p: p.relative_to(ROOT).as_posix()
    flags = tools.cflags + list(extra)
    run_tool(tool_dir, 'cc1plus.exe', flags + [r(ii), '-o', r(asm)])
    text = asm.read_bytes().decode('latin-1')
    if not (tools.line_labels and line_labels.needed(text)):
        asm.write_bytes(local_statics.name_statics(text).encode('latin-1'))
        return
    debug = asm.with_suffix('.debug.s')
    run_tool(tool_dir, 'cc1plus.exe', flags + ['-g', r(ii), '-o', r(debug)])
    try:
        text = line_labels.add_line_labels(text, debug.read_bytes().decode('latin-1'))
    except line_labels.LabelError as error:
        raise VerifyError('%s: %s' % (asm.name, error))
    asm.write_bytes(local_statics.name_statics(text).encode('latin-1'))


def assemble(tool_dir, asm, obj, tools=GAME):
    """Assemble compiler output. The game's own code gets its short loops padded first (asm_filter.py)."""
    r = lambda p: p.relative_to(ROOT).as_posix()
    run = lambda src, dst: run_tool(tool_dir, tools.assembler, tools.asflags + ['-o', r(dst), r(src)])

    def measure(probe_text, markers):
        """Assemble a probe copy and return the instruction words after each marker symbol."""
        probe_asm, probe_obj = asm.with_suffix('.probe.s'), asm.with_suffix('.probe.o')
        probe_asm.write_bytes(probe_text.encode('latin-1'))
        run(probe_asm, probe_obj)
        elf = Elf32(probe_obj)
        found = {}
        for name, value, _, _, shndx in elf.symbols():
            if name in markers and 0 < shndx < len(elf.sections):
                code = elf.contents(elf.sections[shndx])[value:value + 4 * (asm_filter.BRANCH_DISTANCE + 1)]
                found[name] = struct.unpack('<%dI' % (len(code) // 4), code[:len(code) // 4 * 4])
        missing = sorted(set(markers) - set(found))
        if missing:
            raise VerifyError('%s: the assembler dropped loop marker %s' % (probe_asm.name, missing[0]))
        return found

    if not tools.pad_loops:
        run(asm, obj)
        return
    text = asm.read_bytes().decode('latin-1')
    try:
        padded = asm_filter.pad_short_loops(text, measure)
    except asm_filter.FilterError as error:
        raise VerifyError('%s: %s' % (asm.name, error))
    if padded != text:
        asm = asm.with_suffix('.padded.s')
        asm.write_bytes(padded.encode('latin-1'))
    run(asm, obj)


def build(tool_dir, source, defines):
    """Preprocess, compile and assemble one source file. Returns the object path.

    Starting Wine three times takes several seconds, so an object is reused while the
    source, the headers it includes and the flags are all unchanged.
    """
    rel = source.relative_to(ROOT)
    out = BUILD / rel.relative_to('src')
    out.parent.mkdir(parents=True, exist_ok=True)
    ii, asm, obj, stamp = (out.with_suffix(e) for e in ('.ii', '.s', '.o', '.key'))
    tools = tools_for(source)
    key = source_key(source, tools.key + defines)
    if obj.is_file() and stamp.is_file() and stamp.read_text() == key:
        return obj
    stamp.unlink(missing_ok=True)
    # Paths are relative to ROOT, with forward slashes, so Wine never sees a Linux absolute path.
    r = lambda p: p.relative_to(ROOT).as_posix()
    run_tool(tool_dir, 'cpp.exe', CPPFLAGS + ['-D' + d for d in defines] + [rel.as_posix(), r(ii)])
    compile_source(tool_dir, ii, asm, tools)
    assemble(tool_dir, asm, obj, tools)
    stamp.write_text(key)
    return obj


def build_all(function, sources):
    """Run function(source) for every source, a few at a time. Results keep the sources' order."""
    with ThreadPoolExecutor(max_workers=JOBS) as pool:
        return list(pool.map(function, sources))


def load_matched():
    """build/matched.txt -> {address: name}; empty before the first full run."""
    if not MATCHED.is_file():
        return {}
    lines = (line.split() for line in MATCHED.read_text().splitlines())
    return {int(address, 16): name for address, name in lines}


def update_matched(matched, compiled):
    """Add this full run's matches to the list. Returns the listed functions it didn't compile.

    `matched` is {address: name} and `compiled` every address compiled, matching or not. Functions
    are told apart by address, so a renamed one isn't lost. A lost one stays listed, so the
    warning comes back on every run until the function does.
    """
    before = load_matched()
    known = dict(before)
    known.update(matched)
    MATCHED.parent.mkdir(parents=True, exist_ok=True)
    MATCHED.write_text(''.join('0x%08X %s\n' % item for item in sorted(known.items())))
    return {address: name for address, name in sorted(before.items()) if address not in compiled}


def compare(obj_path, game, game_base, addresses, verbose, seen):
    """Compare each function in the object with the game. Returns (bytes, functions, problems).

    Adds {address: (name, whether it matches)} to `seen` for each one.
    """
    obj = Elf32(obj_path)
    text_index, text = obj.section('.text')
    code = obj.contents(text)
    relocs = obj.relocations(text_index)
    symbols = obj.symbols()
    funcs = sorted((value, size, name) for name, value, size, kind, shndx in symbols
                   if shndx == text_index and kind == STT_FUNC)
    starts = [value for value, _, _ in funcs] + [len(code)]
    matched, count, problems = 0, 0, []
    for i, (start, size, name) in enumerate(funcs):
        end = start + size if size else starts[i + 1]
        address = addresses.get(name)
        if address is None:
            problems.append('%s: not in %s' % (name, SYMBOLS.name))
            continue
        seen[address] = name, False
        offset = address - game_base
        if offset < 0 or offset + (end - start) > len(game):
            problems.append('%s: address 0x%08X is outside the game .text' % (name, address))
            continue
        diffs, unchecked = [], 0
        for pos in range(start, end, 4):
            ours, = struct.unpack_from('<I', code, pos)
            theirs, = struct.unpack_from('<I', game, offset + pos - start)
            mask = 0
            if pos in relocs:
                kind, sym = relocs[pos]
                mask = RELOC_MASK.get(kind, RELOC_MASK_DEFAULT)
                target = addresses.get(symbols[sym][0])
                if kind == R_MIPS_26 and target is not None:
                    # A call to a function we know the address of: check where the game's call goes.
                    ours, mask = (ours & ~mask) | (target >> 2 & mask), 0
                else:
                    unchecked += 1
            if (ours ^ theirs) & ~mask & 0xFFFFFFFF:
                diffs.append('    +0x%03x  ours %08X  game %08X' % (pos - start, ours, theirs))
        note = ', %d linker fields unchecked' % unchecked if unchecked else ''
        # Functions are aligned to 8 bytes, so only padding may follow ours. Anything else
        # means the game's function is longer than the one we compiled.
        tail = game[offset + end - start:offset + ((end - start + 7) & ~7)]
        if not diffs and any(tail):
            problems.append('%s: matches as far as it goes, but the game has more code after 0x%08X'
                            % (name, address + end - start))
            continue
        if diffs:
            problems.append('%s: %d of %d words differ at 0x%08X\n%s'
                            % (name, len(diffs), (end - start) // 4, address, '\n'.join(diffs[:12])))
        else:
            matched += end - start
            count += 1
            seen[address] = name, True
            if verbose:
                print('  match 0x%08X %4d bytes  %s%s' % (address, end - start, name, note))
    return matched, count, problems


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--compilers', default=os.environ.get('CASTAWAY_COMPILERS'),
                    help='folder holding %s (or set CASTAWAY_COMPILERS)' % COMPILER)
    ap.add_argument('--slus', default=os.environ.get('CASTAWAY_SLUS'),
                    help='path to SLUS_216.64 (or set CASTAWAY_SLUS)')
    ap.add_argument('-D', dest='defines', action='append', default=[], metavar='NAME',
                    help='preprocessor define, e.g. NON_MATCHING')
    ap.add_argument('-v', '--verbose', action='store_true', help='list every matching function')
    ap.add_argument('sources', nargs='*', type=Path, help='default: every .cpp under src/')
    args = ap.parse_args()
    try:
        if not args.compilers or not args.slus:
            raise VerifyError('give --compilers and --slus, or set CASTAWAY_COMPILERS and CASTAWAY_SLUS')
        enter_sandbox()
        tool_dir = Path(args.compilers).resolve() / COMPILER / TOOL_DIR
        if not (tool_dir / 'cc1plus.exe').is_file():
            raise VerifyError('no cc1plus.exe in %s' % tool_dir)
        check_target(args.slus)
        slus = Elf32(args.slus)
        _, text = slus.section('.text')
        game, game_base = slus.contents(text), text['addr']
        addresses = load_symbols()
        sources = [p.resolve() for p in args.sources] or sorted(SRC.rglob('*.cpp'))
        total, count, failed, seen, statics = 0, 0, 0, {}, {}
        objects = build_all(lambda source: build(tool_dir, source, args.defines), sources)
        for source, obj in zip(sources, objects):
            print(source.relative_to(ROOT).as_posix())
            matched, functions, problems = compare(obj, game, game_base, addresses, args.verbose, seen)
            found, wrong = local_statics.check(Elf32(obj), addresses, slus)
            statics.update(found)
            problems += wrong + local_statics.overlaps(found, addresses)
            total += matched
            count += functions
            failed += len(problems)
            for p in problems:
                print('  FAIL ' + p)
        print('%d functions match: %d bytes, %.3f%% of the game code; %d problems'
              % (count, total, 100.0 * total / len(game), failed))
        print('%d function-local statics checked' % len(statics))
        if not args.sources and not args.defines:
            lost = update_matched({a: name for a, (name, matches) in seen.items() if matches}, seen)
            for address, name in list(lost.items())[:LOST_SHOWN]:
                print('  LOST 0x%08X %s' % (address, name))
            if lost:
                print('warning: %d functions that matched before are no longer compiled; if that is meant, delete %s'
                      % (len(lost), MATCHED.relative_to(ROOT).as_posix()))
        return 1 if failed else 0
    except VerifyError as e:
        print('verify: ' + str(e), file=sys.stderr)
        return 2


if __name__ == '__main__':
    sys.exit(main())
