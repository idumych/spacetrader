#!/usr/bin/env python3
"""Fence Palm UI functions out of the core build, or make functions public.

palm-ui-fence.py FILE.c fence NAME...    wrap each function in #ifdef PALM_UI
palm-ui-fence.py FILE.c public NAME...   drop 'static' from each definition
palm-ui-fence.py FILE.c unfence NAME...  undo fence
A porting aid: the fenced code is the reference for the Haiku screens and
is deleted once each screen is ported.
"""
import re, sys
path, mode, names = sys.argv[1], sys.argv[2], sys.argv[3:]
src = open(path).read()

def body_end(s, i):
    """Index just past the '}' matching the '{' at s[i], skipping strings and comments."""
    depth = 0
    while i < len(s):
        c = s[i]
        if s.startswith('//', i):
            i = s.index('\n', i)
        elif s.startswith('/*', i):
            i = s.index('*/', i) + 1
        elif c in '"\'':
            i += 1
            while s[i] != c:
                i += 2 if s[i] == '\\' else 1
        elif c == '{':
            depth += 1
        elif c == '}':
            depth -= 1
            if depth == 0:
                return i + 1
        i += 1
    sys.exit('unbalanced braces')
for n in names:
    # the definition: return type and name at line start, body to a '}' at line start
    m = re.search(r'^(?:static\s+)?[A-Za-z][\w \*]*?\b%s\s*\([^;{]*\)[ \t]*(?://[^\n]*)?\s*\{' % re.escape(n), src, re.M)
    if not m:
        sys.exit('%s: no definition of %s' % (path, n))
    start, end = m.start(), body_end(src, m.end() - 1)
    body = src[start:end]
    if mode == 'unfence':
        pre, post = '#ifdef PALM_UI\n', '\n#endif\n'
        if not (src[:start].endswith(pre) and src[end:].startswith(post)):
            sys.exit('%s: %s is not fenced' % (path, n))
        src = src[:start - len(pre)] + body + src[end + len(post):]
        continue
    if mode == 'fence':
        new = '#ifdef PALM_UI\n' + body + '\n#endif\n'
        # also fence a separate static prototype, if any
    else:
        new = re.sub(r'^static\s+', '', body)
    src = src[:start] + new + src[end:]
    if mode == 'public':
        src = re.sub(r'^static\s+([^\n;]*\b%s\s*\([^;{]*\);)' % re.escape(n), r'\1', src, flags=re.M)
open(path, 'w').write(src)
