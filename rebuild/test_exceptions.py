#!/usr/bin/env python3
"""Check that each exception in rebuild/exceptions.txt still refuses wrong values.

Usage: test_exceptions.py   (in WSL, after a rebuild, with CASTAWAY_SLUS set)

For every listed function it finds the object the last rebuild compiled, then checks that the
function is settled only when it is listed and only with the right addresses: the rebuild must
accept it as listed, refuse it unlisted, and refuse it when an address its constants point at
is wrong or missing. Exit status is 0 only when every check holds.
"""
import os
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import rebuild  # noqa: E402
from rebuild import verify  # noqa: E402


def objects_holding(names):
    """{function: path of the rebuild's raw object whose section holds it}."""
    found = {}
    for path in sorted(rebuild.WORK.rglob('*.raw.o')):
        obj = verify.Elf32(path)
        for section in obj.sections:
            name = section['name'][len('.text.'):]
            if section['name'].startswith('.text.') and name in names:
                found[name] = path
    return found


def ptmf_targets(path):
    """The functions our .rodata points at through pointers to member functions."""
    obj = verify.Elf32(path)
    names = [s['name'] for s in obj.sections]
    if '.rodata' not in names:
        return set()
    index = names.index('.rodata')
    ro, relocs, symbols = obj.contents(obj.sections[index]), obj.relocations(index), obj.symbols()
    return {rebuild.ptmf(ro, relocs, symbols, offset - 4)[1] for offset in relocs
            if rebuild.ptmf(ro, relocs, symbols, offset - 4)}


def main():
    slus = verify.Elf32(os.environ['CASTAWAY_SLUS'])
    addresses = verify.load_symbols()
    exceptions = rebuild.load_exceptions()
    listed = {name for name, kind in exceptions.items() if kind == 'ptmf'}
    where = objects_holding(listed)
    out = rebuild.WORK / 'test_exceptions.o'
    failures = 0

    def check(label, got):
        nonlocal failures
        failures += not got
        print('  %s %s' % ('ok  ' if got else 'FAIL', label))

    for name in sorted(listed):
        print(name)
        if name not in where:
            check('built by the last rebuild', False)
            continue
        path = where[name]
        settle = lambda allow, table: rebuild.resolve_local_data(path, out, table, slus, frozenset(allow))
        excepted, wanted = settle([name], addresses)
        check('settled while listed', name in excepted)
        excepted, wanted = settle([], addresses)
        check('refused and reported while not listed', name not in excepted and name in wanted)
        for target in sorted(ptmf_targets(path)):
            wrong = dict(addresses)
            wrong[target] += 8
            check('refused when %s is 8 bytes off' % target, name not in settle([name], wrong)[0])
            del wrong[target]
            check('refused when %s has no address' % target, name not in settle([name], wrong)[0])
    out.unlink(missing_ok=True)
    print('%d failures' % failures)
    return 1 if failures else 0


if __name__ == '__main__':
    sys.exit(main())
