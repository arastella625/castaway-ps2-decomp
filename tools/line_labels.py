"""Put a label at every source line in the compiler's assembly output, as the game's build had.

SN's assembler keeps at least two instructions between a label or a branch's delay slot and a
following div.s or sqrt.s, and adds the nops that takes. The game was compiled with debug
information (-g), where the compiler puts a label at every source line and at every scope, and was
stripped afterwards. Without those labels the nops before most divisions are missing.

Only the labels are wanted. The rest of what -g adds (the debug records, which the assembler can
crash on, and copies of inline functions that the game's linker threw away) is left out: the
caller compiles the file twice, with and without -g, and this module copies the positions of the
labels from one to the other. Both must hold the same instructions, or the build stops.
"""
import re

VERSION = '1'  # part of the build cache key: change it whenever the output can change

ENT = re.compile(r'^\s*\.ent\s+(\S+)')
END = re.compile(r'^\s*\.end\s+(\S+)')
DEBUG_LABEL = re.compile(r'^\$L(M|BB|BE|scope|text)\w*:')
LOCAL_LABEL = re.compile(r'\$L(C?)\d+')


DIVISION = re.compile(r'^\s*r?(div|sqrt)\.s\b', re.M)


def needed(text):
    """Only the nops before these instructions depend on the labels, so other files can skip them."""
    return DIVISION.search(text) is not None


class LabelError(Exception):
    """The two compilations don't hold the same code. The build should stop."""


def functions(lines):
    """Yield (name, index of the first line, index after the last) for each function."""
    name = None
    for index, line in enumerate(lines):
        start = ENT.match(line)
        if start:
            name, first = start.group(1), index + 1
        elif name and END.match(line):
            yield name, first, index
            name = None


def content(line):
    """A line without its label numbers, or None if it is blank or a debug record."""
    line = line.strip()
    if not line or line.startswith('.stab'):
        return None
    return LOCAL_LABEL.sub(r'$L\1', line)


def debug_positions(lines):
    """({line number among the lines that count: a debug label stands before it}, those lines)."""
    marks, kept = set(), []
    for line in lines:
        if DEBUG_LABEL.match(line):
            marks.add(len(kept))
        elif content(line) is not None:
            kept.append(content(line))
    return marks, kept


def add_line_labels(plain, debug):
    """Return `plain` with a label wherever `debug`, the same file compiled with -g, has one."""
    source = debug.splitlines()
    wanted = {name: debug_positions(source[first:last]) for name, first, last in functions(source)}
    lines = plain.splitlines(keepends=True)
    ending = '\r\n' if lines and lines[0].endswith('\r\n') else '\n'
    out, done, number = [], 0, 0
    for name, first, last in functions(lines):
        if name not in wanted:
            raise LabelError('%s is missing from the compilation with -g' % name)
        marks, expected = wanted[name]
        ours = [content(line) for line in lines[first:last] if content(line) is not None]
        if ours != expected:
            raise LabelError('%s compiles to other code with -g' % name)
        out += lines[done:first]
        position = 0
        for line in lines[first:last]:
            if content(line) is not None:
                if position in marks:
                    number += 1
                    out.append('$LM%d:%s' % (number, ending))
                position += 1
            out.append(line)
        done = last
    return ''.join(out + lines[done:])


def self_test():
    """Check the copying without a compiler. Exits non-zero on a failure."""
    plain = '\t.ent\tf\nf:\n\tmul.s\t$f1,$f1,$f2\n\tdiv.s\t$f1,$f1,$f2\n\tb\t$L4\n\t.end\tf\n\t.word 1\n'
    debug = ('.stabs "x"\n\t.ent\tf\n$LM1:\n\t.stabn 68,0,1,$LM1\nf:\n\tmul.s\t$f1,$f1,$f2\n$LM2:\n$LBB2:\n'
             '\tdiv.s\t$f1,$f1,$f2\n\tb\t$L9\n\t.end\tf\n\t.ent\tcopy\ncopy:\n\t.end\tcopy\n')
    assert add_line_labels(plain, debug) == (
        '\t.ent\tf\n$LM1:\nf:\n\tmul.s\t$f1,$f1,$f2\n$LM2:\n\tdiv.s\t$f1,$f1,$f2\n\tb\t$L4\n\t.end\tf\n\t.word 1\n')
    for bad in (debug.replace('div.s', 'add.s'), debug.replace('.ent\tf', '.ent\tg')):
        try:
            add_line_labels(plain, bad)
        except LabelError:
            continue
        raise AssertionError('accepted:\n' + bad)
    print('line_labels: self-test passed')


if __name__ == '__main__':
    import sys
    if sys.argv[1:] != ['--self-test']:
        sys.exit('usage: line_labels.py --self-test\n(the module itself is called by tools/verify.py)')
    self_test()
