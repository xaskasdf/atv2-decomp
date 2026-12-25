"""The names of the few functions which are members of real classes (include/curated/classes.h), as the C sources write
them: Class::Name is Class_Name, a destructor Class_dtor; the compiler's thunk to it which moves `this` by N is
Class_Name_thunkN."""
import re

MEMBER = re.compile(r'(\w+?)__(\d+)([A-Za-z_]\w*)$')
THUNK = re.compile(r'@(\d+)@\d+@(.+)$')
SPECIAL = {'__dt': 'dtor', '__ct': 'ctor'}


def plain(symbol):
    """a symbol of an object -> the function's name without its parameters"""
    m = THUNK.match(symbol)
    if m:
        return '%s_thunk%s' % (plain(m.group(2)), m.group(1))
    m = MEMBER.match(symbol)
    if m:
        size, rest = int(m.group(2)), m.group(3)
        if rest[size:size + 1] == 'F':
            return '%s_%s' % (rest[:size], SPECIAL.get(m.group(1), m.group(1)))
    return symbol.split('__F')[0] or symbol
