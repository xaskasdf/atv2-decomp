"""zlib: the units of the game which are public source, unmodified, compiled with a compiler of their own.

src/zlib has the files of zlib 1.0 as they were published, so they hold no comments with addresses: config/zlib.csv gives
those of the functions (with their size) and of the variables. src/zlib/include has the few declarations of the C library
which they include. The compiler is a derived one: see tools/derive_compiler.py."""
import csv
import functools

FOLDER = 'src/zlib'
COMPILER = 'compiler/mwcps2-2.3-zlib/mwccmips.exe'
FLAGS = ['-c', '-O4,p', '-enum', 'min', '-str', 'readonly', '-nosyspath', '-I' + FOLDER, '-I' + FOLDER + '/include']


@functools.lru_cache(None)
def table():
    """unit -> [(name, address, size)]; size 0: a variable"""
    d = {}
    for r in csv.DictReader(open('config/zlib.csv')):
        d.setdefault(r['unit'], []).append((r['name'], int(r['address'], 16), int(r['size'] or 0)))
    return d


def is_unit(tu):
    return tu in table()


def source(tu):
    return '%s/%s.c' % (FOLDER, tu)


def functions(tu):
    return [r for r in table()[tu] if r[2]]


def variables(tu):
    """name -> address: the unit's own ones first, then what it may use of the others"""
    d = {}
    for unit in [tu] + [u for u in table() if u != tu]:
        for name, address, size in table()[unit]:
            if not size:
                d.setdefault(name, address)
    return d
