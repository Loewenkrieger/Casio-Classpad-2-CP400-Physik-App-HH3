"""Explicitly marked C++ note literals, preserved byte-for-byte in wissen.txt."""
import ast
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
LITERAL = r'"(?:\\.|[^"\\])*"'
MARKED = re.compile(r'PHYSIK_NOTE\((\d+),\s*((?:' + LITERAL + r'\s*)+)\)')


def string_value(literals):
    return "".join(ast.literal_eval(s) for s in re.findall(LITERAL, literals)).encode("ascii")


def records():
    result = {}
    for path in sorted((ROOT / "src").glob("*.cpp")):
        for match in MARKED.finditer(path.read_text(encoding="ascii")):
            index = int(match[1])
            raw = string_value(match[2])
            if index in result and result[index] != raw:
                raise ValueError("Duplicate runtime note ID")
            result[index] = raw
    if sorted(result) != list(range(len(result))):
        raise ValueError("Runtime note IDs must be contiguous")
    return [result[i] for i in range(len(result))]
