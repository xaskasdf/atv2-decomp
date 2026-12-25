"""Compiled files are kept in build/cache under a hash of what they were made from: the source, every header it
includes, the flags and the compiler. A file which did not change is not compiled again. What was found about an object
(how it links, how it compares) is kept in build/cache/found, with the hash of everything it depends on."""
import concurrent.futures
import functools
import hashlib
import os
import pickle
import re

CACHE = 'build/cache'
INCLUDE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*(["<])([^">\n]+)[">]', re.M)


def jobs():
    return int(os.environ.get('JOBS') or os.cpu_count() or 2)


@functools.lru_cache(None)
def read(path):
    with open(path, 'rb') as f:
        return f.read()


@functools.lru_cache(None)
def file_hash(path):
    return hashlib.sha256(read(path)).hexdigest()


@functools.lru_cache(None)
def includes_of(path):
    return INCLUDE.findall(read(path).decode('latin-1'))


@functools.lru_cache(None)
def is_file(path):
    return os.path.isfile(path)


def closure(source, dirs):
    """the source and the files it includes, also those of an #if which is not taken"""
    seen, todo = [], [os.path.normpath(source)]
    while todo:
        path = todo.pop()
        if path in seen:
            continue
        seen.append(path)
        for quote, name in includes_of(path):
            for d in ([os.path.dirname(path)] if quote == '"' else []) + list(dirs):
                p = os.path.normpath(os.path.join(d, name))
                if is_file(p):
                    todo.append(p)
                    break
    return sorted(seen)


def key(source, dirs, *settings):
    h = hashlib.sha1(repr(settings).encode())
    for p in closure(source, dirs):
        h.update(('%s %s\n' % (p, file_hash(p))).encode())
    return os.path.join(CACHE, h.hexdigest())


def each(work, items, n=None):
    """work(item) for all of them, some at the same time, results in order"""
    os.makedirs(CACHE, exist_ok=True)
    with concurrent.futures.ThreadPoolExecutor(n or jobs()) as pool:
        return list(pool.map(work, items))


def of_files(*paths):
    """one hash for the contents of some files"""
    return hashlib.sha256(repr([(p, file_hash(p)) for p in paths]).encode()).hexdigest()


def found(name, key):
    """what keep() stored under this name, if it was for the same key; else None"""
    try:
        with open(os.path.join(CACHE, 'found', name), 'rb') as f:
            return pickle.load(f) if pickle.load(f) == key else None
    except (OSError, EOFError, ValueError, AttributeError, ImportError, pickle.UnpicklingError):
        return None


def keep(name, key, value):
    path = os.path.join(CACHE, 'found', name)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    tmp = '%s.%d' % (path, os.getpid())
    with open(tmp, 'wb') as f:
        pickle.dump(key, f)
        pickle.dump(value, f)
    os.replace(tmp, path)
    return value
