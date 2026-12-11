#!/usr/bin/env python3
"""Guard common diagnostic-producing sites against new scattered literals.

This deliberately scans application C++ only, not tests, vendor code or the
standalone Bash provisioner. It is a lightweight ownership check, not a parser.
"""
from pathlib import Path
import re
import sys

root = Path(__file__).resolve().parents[1]
# Consume strings/character literals before comment markers inside those literals.
tokens = re.compile(r'"(?:[^"\\]|\\.)*"|\'(?:[^\'\\]|\\.)*\'|//[^\n]*|/\*.*?\*/', re.S)

def without_comments(text):
    def replace(match):
        value = match.group()
        if value.startswith(('//', '/*', "'")):
            return ''.join('\n' if c == '\n' else ' ' for c in value)
        return value
    return tokens.sub(replace, text)

patterns = [
    (r'\bthrow\s+[\w:]+\s*\(\s*"', 'exception text must come from Error'),
    (r'\bfail\s*\(\s*"', 'failure text must come from Error'),
    (r'\.(?:error|notice)\s*=\s*"', 'diagnostic text must come from Error'),
    (r'\b(?:std::)?cerr\s*<<', 'use Error::show or Error::showException'),
    (r'\breturn\s+"(?:Usage:|Unknown |Invalid |Cannot |Failed |No .* found)',
     'returned diagnostic text must come from Error'),
]
failures = []
for folder in ('src', 'include'):
    for path in sorted((root / folder).rglob('*')):
        if path.suffix not in ('.cpp', '.hpp') or path.name in ('Error.cpp', 'Error.hpp'):
            continue
        text = without_comments(path.read_text())
        for pattern, reason in patterns:
            for match in re.finditer(pattern, text):
                line = text.count('\n', 0, match.start()) + 1
                failures.append(f'{path.relative_to(root)}:{line}: {reason}')
if failures:
    print('\n'.join(failures), file=sys.stderr)
    sys.exit(1)
print('PASS: application diagnostic producers use the central Error catalog')
