#!/usr/bin/env python3
"""Lays a Small source out on the lines its module records.

Usage: python3 tools/scriptlines.py KIT MODULE FILE

A module compiled with sc -d1 holds the file and the line of every statement, so its source must have each function
where the original had it. Ours have other comments; what fixes the place of a function is a mark on the line above it
with the line of its first statement, one for all the versions of the library of the channels (KIT) or one for each,
which holds for the next ones too until another (6a, an earlier 6, has those of 6 where it has none); a name gives the
line for one module alone, which was compiled with a file a little older or newer than the others:

    /* @line 24 */        /* @line 6:113 7:118 */        /* @line 57 SoundDefault:56 */

The modules number the files too. Where the original included others of which the modules hold nothing, a mark in their
place gives how many, and as many empty files are included there:

    /* @files 2 */

Between the functions, comments and blank lines are dropped and blank lines added until the next one falls in its place;
inside a function every line stays as it is, but a mark on a line of its own gives the line of what comes after it. The
directives that choose by KIT, or by a name that the script itself defines or not (#if defined NAME), would take lines
too: the branches of the others go away with them. A file without marks is left alone. Used by
tools/scriptcheck.py.
"""
import re
import sys

MARK = re.compile(r'/\* @line ([\w: ]+) \*/$', re.M)
FILES = re.compile(r'^/\* @files (\d+) \*/(?= //|$)', re.M)
EMPTY = 'empty.inc'     # tools/scriptcheck.py writes it next to the files laid out
TOKEN = re.compile(r'("(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])+\')|//[^\n]*|/\*.*?\*/', re.S)
VERSION = re.compile(r'#if KIT (?:<|>=) \d+(?: (?:\|\||&&) KIT (?:<|>=) \d+)?(?= //|$)')
DEFINED = re.compile(r'#if defined ([A-Z][A-Z_]*)(?= //|$)')
DEFINE = re.compile(r'^(?:#define|const) (\w+)', re.M)
WIDTH = 240     # of a line that holds several declarations, where there is no room for one on each


def code_lines(lines):
    """The lines that are left without comments and blank lines."""
    text = TOKEN.sub(lambda m: m[1] or '', '\n'.join(lines))
    return [line.rstrip() for line in text.split('\n') if line.strip()]


def line_of(mark, kit, module):
    """The line a mark gives for a module and its version of the library, None when the function is not in it."""
    lines = {version: int(line) for version, _, line in (word.rpartition(':') for word in mark.split())}
    versions = [int(v) for v in lines if v.isdigit() and int(v) <= int(kit[0])]
    return lines.get(module) or lines.get(kit) or lines.get(str(max(versions)) if versions else '')


def pack(lines, room):
    """The lines put together until they fit; the directives stay on their own."""
    out = []
    left = len(lines)
    for line in lines:
        directive = line.lstrip().startswith('#')
        if (out and left > room and not directive and not out[-1].lstrip().startswith('#')
                and len(out[-1]) + len(line) < WIDTH):
            out[-1] += ' ' + line.strip()
            left -= 1
        else:
            out.append(line)
    return out


def select(lines, kit, names):
    """The lines for a version of the library and the names that a script defines, without the directives."""
    out = []
    blocks = []     # of each #if open: whether its lines are kept, None for one that depends on something else
    for line in lines:
        words = line.split()
        test = VERSION.match(' '.join(words))
        if test:
            keep = [(int(kit[0]) < int(n)) == (sign == '<') for sign, n in re.findall(r'KIT (<|>=) (\d+)', test[0])]
            blocks.append(all(keep) if '&&' in test[0] else any(keep))
            continue
        test = DEFINED.match(' '.join(words))
        if test:
            blocks.append(test[1] in names)
            continue
        if words and words[0] == '#if':
            blocks.append(None)
        elif words and words[0] in ('#else', '#endif') and blocks[-1] is not None:
            keep = blocks.pop()
            if words[0] == '#else':
                blocks.append(not keep)
            continue
        elif words and words[0] == '#endif':
            blocks.pop()
        if False not in blocks:
            out.append(line)
    return out


def extent(src, head):
    """The first statement and the end of the function that starts at head."""
    if src[head].endswith(';'):
        return head, head               # a function on one line
    if src[head].endswith(')') and src[head + 1].startswith((' ', '\t')):
        return head + 1, head + 1       # a function without braces: one statement
    first = next(k for k in range(head, len(src)) if src[k].endswith('{')) + 1
    while not src[first].strip() or src[first].lstrip().startswith(('/*', '//')):
        first += 1
    return first, src.index('}', first)


def lay_out(text, kit, module, names):
    """The text with every marked function on its line; ValueError when what comes before does not fit."""
    src = select(text.split('\n'), kit, names)
    out = []
    pending = []
    i = 0
    while i < len(src):
        mark = MARK.match(src[i])
        line = mark and line_of(mark[1], kit, module)
        if not line:
            if not mark:
                files = FILES.match(src[i])
                pending += [f'#include "{EMPTY}"'] * int(files[1]) if files else [src[i]]
            i += 1
            continue
        head = i + 1
        try:
            first, end = extent(src, head)
        except (IndexError, StopIteration, ValueError):
            raise ValueError(f'line {line}: no whole function below the mark')
        room = line - (first - head) - 1 - len(out)
        code = pack(code_lines(pending), room)
        if room < len(code):
            raise ValueError(f'line {line}: {len(code)} lines before {src[head]}, room for {room}')
        out += code + [''] * (room - len(code))
        for text in src[head:end + 1]:
            mark = MARK.match(text.strip())
            if not mark:
                out.append(text)
                continue
            room = line_of(mark[1], kit, module) - 1 - len(out)
            if room < 0:
                raise ValueError(f'line {mark[1]}: marked on line {len(out) + 1}')
            out += [''] * room
        pending = []
        i = end + 1
    return '\n'.join(out + pending)


if __name__ == '__main__':
    if len(sys.argv) != 4 or not re.fullmatch('[1-9]a?', sys.argv[1]):
        sys.exit(__doc__.split('\n\n')[1])
    with open(sys.argv[3], encoding='latin-1') as f:
        source = f.read()
    print(lay_out(source, sys.argv[1], sys.argv[2], DEFINE.findall(source)))
