"""Give a function's own statics names that config/symbols.txt can list.

The compiler numbers them within the file (empty.3, and _$tmp_0.4 for the flag that says a guarded
one is built), and the function that destroys one at exit is __tcf_0. Those numbers move when the
file changes, so this pass rewrites the assembly before it is assembled:

    empty.3     ->  GetUserName__C11ObjSelector$empty
    _$tmp_0.4   ->  GetUserName__C11ObjSelector$guard
    __tcf_0     ->  GetUserName__C11ObjSelector$exit

A second one of the same name in a function gets $empty_2, and so on. The first part is the function
the compiler wrote out right after the static. It is only a label: when another function inlines that
one, both use the same static, and each is checked on its own.

After that a static is a symbol like any other. It needs an address in config/symbols.txt, the exit
function is compared with the game's code there, and check() compares the static itself.
"""
import re

VERSION = '1'  # part of the build cache key: change it whenever the output can change
ENT = re.compile(r'^\t\.ent\t(\S+)')
DEFINED = re.compile(r'^([\w$]+)\.(\d+):')
GUARD = re.compile(r'_\$tmp_\d+$')
EXIT = re.compile(r'__tcf_\d+$')
SHT_PROGBITS, SHT_NOBITS = 1, 8


def name_statics(text):
    names, waiting, used = {}, [], set()
    for line in text.splitlines():
        found = DEFINED.match(line)
        if found:
            guard = GUARD.match(found.group(1))
            waiting.append((found.group(0)[:-1], 'guard' if guard else found.group(1)))
        found = ENT.match(line)
        if not found:
            continue
        if EXIT.match(found.group(1)):
            waiting.append((found.group(1), 'exit'))
            continue
        for old, base in waiting:
            new, n = '%s$%s' % (found.group(1), base), 1
            while new in used:
                n += 1
                new = '%s$%s_%d' % (found.group(1), base, n)
            used.add(new)
            names[old] = new
        waiting = []
    if not names:
        return text
    either = '|'.join(re.escape(n) for n in sorted(names, key=len, reverse=True))
    text = re.sub(r'(?<![\w$])(%s)(?![\w$])' % either, lambda m: names[m.group(1)], text)
    # The exit function is local to its file; the rebuild's linker script has to see it.
    return re.sub(r'(?m)^(\t\.ent\t(\S+\$exit(?:_\d+)?)(\r?))$', r'\t.globl\t\2\3\n\1', text)


def is_static(name):
    """Is this a name name_statics() made? (_Class$member starts with an underscore and has no function part.)"""
    owner, dollar, _ = name.partition('$')
    return bool(dollar) and '__' in owner[1:]


def check(obj, addresses, slus):
    """Compare the statics an object defines with the game. Returns ({name: (address, size)}, problems)."""
    good, problems = {}, []
    for name, value, size, kind, index in obj.symbols():
        if kind == 2 or not 0 < index < len(obj.sections) or not is_static(name):
            continue
        section = obj.sections[index]
        if section['name'] == '.rodata':
            continue  # a constant: rebuild.py compares it with the copy the game's code points at
        address = addresses.get(name)
        if address is None:
            problems.append('%s: a static with no address in symbols.txt' % name)
            continue
        home = [s for s in slus.sections if s['addr'] <= address and address + size <= s['addr'] + s['size']
                and s['type'] in (SHT_PROGBITS, SHT_NOBITS) and s['addr']]
        if not size or len(home) != 1:
            problems.append('%s: no section of the game holds %d bytes at 0x%08X' % (name, size, address))
        elif section['type'] != home[0]['type']:
            problems.append('%s: 0x%08X is in the game\'s %s, ours is in %s'
                            % (name, address, home[0]['name'], section['name']))
        elif section['type'] == SHT_PROGBITS:
            pointers = [o for o in obj.relocations(index) if value <= o < value + size]
            start = home[0]['offset'] + address - home[0]['addr']
            if pointers:
                problems.append('%s: holds an address, which this check does not follow' % name)
            elif obj.contents(section)[value:value + size] != slus.data[start:start + size]:
                problems.append('%s: its first value differs from the game\'s at 0x%08X' % (name, address))
            else:
                good[name] = address, size
        else:
            good[name] = address, size
    return good, problems


def overlaps(found, addresses):
    """Statics whose bytes another name in symbols.txt also claims."""
    out = []
    spots = sorted((a, n) for n, a in addresses.items())
    for name, (address, size) in sorted(found.items()):
        out += ['%s: 0x%08X is inside it and belongs to %s' % (name, a, n)
                for a, n in spots if n != name and address <= a < address + size]
    return out


def self_test():
    """Check the renaming without a compiler. Exits non-zero on a failure."""
    text = ('empty.3:\n\t.space\t4\n_$tmp_0.4:\n\t.space\t4\n\t.ent\t__tcf_0\n__tcf_0:\n\tla\t$4,empty.3\n'
            '\t.end\t__tcf_0\n\t.ent\tGet__C1A\nGet__C1A:\n\tla\t$2,empty.3\n\tla\t$4,__tcf_0\n'
            '\tlw\t$3,_$tmp_0.4\n\t.end\tGet__C1A\nempty.13:\n\t.ent\tGet__C1B\n\tla\t$2,empty.13\n')
    out = name_statics(text)
    assert 'Get__C1A$empty:' in out and 'Get__C1B$empty:' in out and 'lw\t$3,Get__C1A$guard' in out, out
    assert '\t.globl\tGet__C1A$exit\n\t.ent\tGet__C1A$exit\n' in out, out
    assert 'empty.' not in out and '__tcf_' not in out and '_$tmp_' not in out, out
    plain = '\t.ent\tf\nf:\n\tjr\t$31\n\t.end\tf\n'
    assert name_statics(plain) == plain
    assert is_static('Get__C1A$empty') and not is_static('_5Class$member') and not is_static('Get__C1A')
    print('local_statics: self-test passed')


if __name__ == '__main__':
    import sys
    if sys.argv[1:] != ['--self-test']:
        sys.exit('usage: local_statics.py --self-test\n(the module itself is called by tools/verify.py)')
    self_test()
