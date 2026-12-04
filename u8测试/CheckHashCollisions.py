#!/usr/bin/env python3
"""Scan project C++ sources for _hash literals and report FNV-1a collisions."""

import argparse
from collections import defaultdict
from pathlib import Path
import re
import sys


FNV_BASIS = 14695981039346656037
FNV_PRIME = 1099511628211
SIZE_T_MASK = (1 << 64) - 1
SOURCE_EXTENSIONS = {
    ".c", ".cc", ".cpp", ".cxx", ".h", ".hh", ".hpp", ".hxx",
    ".inc", ".inl", ".ipp", ".ixx", ".mm",
}
RAW_PREFIXES = ("u8R", "uR", "UR", "LR", "R")
STRING_PREFIXES = ("u8", "u", "U", "L")
CHAR_PREFIXES = ("u8", "u", "U", "L")
HEX_DIGITS = re.compile(r"[0-9a-fA-F]")
SCRIPT_DIR = Path(__file__).resolve().parent
PROJECT_ROOT = SCRIPT_DIR.parent
DEFAULT_SOURCE_DIR = PROJECT_ROOT / "source"


def parse_literal(text, start):
    """Return (prefix, content, end, is_raw, quote) for a C++ literal."""
    prefix = ""
    quote_start = start
    is_raw = False

    raw_prefix = next(
        (item for item in RAW_PREFIXES if text.startswith(item + '"', start)),
        None,
    )
    if raw_prefix is not None:
        prefix = raw_prefix[:-1]
        quote_start = start + len(raw_prefix)
        is_raw = True
    else:
        string_prefix = next(
            (item for item in STRING_PREFIXES if text.startswith(item + '"', start)),
            None,
        )
        char_prefix = next(
            (item for item in CHAR_PREFIXES if text.startswith(item + "'", start)),
            None,
        )
        prefix = string_prefix or char_prefix or ""
        quote_start = start + len(prefix)

    if quote_start >= len(text) or text[quote_start] not in ('"', "'"):
        return None

    quote = text[quote_start]
    if is_raw:
        delimiter_start = quote_start + 1
        open_paren = text.find("(", delimiter_start, delimiter_start + 17)
        if open_paren < 0:
            return None
        delimiter = text[delimiter_start:open_paren]
        if any(char.isspace() or char in "\\)" for char in delimiter):
            return None
        close = ")" + delimiter + '"'
        close_start = text.find(close, open_paren + 1)
        if close_start < 0:
            return None
        return prefix, text[open_paren + 1:close_start], close_start + len(close), True, quote

    index = quote_start + 1
    content_start = index
    while index < len(text):
        if text[index] == "\\":
            index += 2
        elif text[index] == quote:
            return prefix, text[content_start:index], index + 1, False, quote
        else:
            index += 1
    return None


def iter_hash_literals(text):
    """Yield (literal content, prefix, is_raw, line) for _hash suffixes."""
    index = 0
    while index < len(text):
        if text.startswith("//", index):
            newline = text.find("\n", index + 2)
            index = len(text) if newline < 0 else newline + 1
            continue
        if text.startswith("/*", index):
            end = text.find("*/", index + 2)
            index = len(text) if end < 0 else end + 2
            continue

        literal = parse_literal(text, index)
        if literal is None:
            index += 1
            continue

        prefix, content, end, is_raw, quote = literal
        if quote == '"':
            suffix_end = end + len("_hash")
            if text.startswith("_hash", end) and (
                suffix_end == len(text)
                or not (text[suffix_end].isalnum() or text[suffix_end] == "_")
            ):
                yield content, prefix, is_raw, text.count("\n", 0, index) + 1
        index = end


def literal_bytes(content, is_raw):
    """Convert a narrow C++ literal's contents to its bytes."""
    if is_raw:
        return content.encode("utf-8")

    result = bytearray()
    simple_escapes = {
        "'": ord("'"),
        '"': ord('"'),
        "?": ord("?"),
        "\\": ord("\\"),
        "a": 7,
        "b": 8,
        "f": 12,
        "n": 10,
        "r": 13,
        "t": 9,
        "v": 11,
    }
    index = 0
    while index < len(content):
        char = content[index]
        if char != "\\":
            result.extend(char.encode("utf-8"))
            index += 1
            continue

        index += 1
        if index >= len(content):
            raise ValueError("ends with an incomplete escape sequence")
        escape = content[index]
        if escape in simple_escapes:
            result.append(simple_escapes[escape])
            index += 1
        elif escape in "\r\n":
            if escape == "\r" and index + 1 < len(content) and content[index + 1] == "\n":
                index += 1
            index += 1
        elif escape in "01234567":
            end = index + 1
            while end < len(content) and end < index + 3 and content[end] in "01234567":
                end += 1
            value = int(content[index:end], 8)
            if value > 0xFF:
                raise ValueError("octal escape does not fit in one byte")
            result.append(value)
            index = end
        elif escape == "x":
            end = index + 1
            while end < len(content) and HEX_DIGITS.fullmatch(content[end]):
                end += 1
            if end == index + 1:
                raise ValueError("hex escape has no digits")
            value = int(content[index + 1:end], 16)
            if value > 0xFF:
                raise ValueError("hex escape does not fit in one byte")
            result.append(value)
            index = end
        elif escape in ("u", "U"):
            digits = 4 if escape == "u" else 8
            end = index + 1 + digits
            value_text = content[index + 1:end]
            if len(value_text) != digits or not all(
                HEX_DIGITS.fullmatch(char) for char in value_text
            ):
                raise ValueError("invalid universal character escape")
            result.extend(chr(int(value_text, 16)).encode("utf-8"))
            index = end
        else:
            raise ValueError(f"unsupported escape sequence \\{escape}")
    return bytes(result)


def fnv1a_64(value):
    result = FNV_BASIS
    for byte in value:
        result = ((result ^ byte) * FNV_PRIME) & SIZE_T_MASK
    return result


def scan_source(source_dir):
    hashes = defaultdict(lambda: defaultdict(lambda: defaultdict(list)))
    errors = []
    scanned_files = 0
    call_count = 0

    for path in sorted(source_dir.rglob("*")):
        if not path.is_file() or path.suffix.lower() not in SOURCE_EXTENSIONS:
            continue
        relative = path.relative_to(source_dir)
        if any("thirdparty" in part.casefold() for part in relative.parts):
            continue

        try:
            text = path.read_text(encoding="utf-8-sig")
            scanned_files += 1
            for content, prefix, is_raw, line in iter_hash_literals(text):
                if prefix:
                    raise ValueError(
                        f"{relative}:{line}: prefixed _hash literal {prefix}... "
                        "is not supported by operator\"\" _hash"
                    )
                try:
                    value = literal_bytes(content, is_raw)
                except ValueError as error:
                    raise ValueError(f"{relative}:{line}: {error}") from error
                hashes[fnv1a_64(value)][value][content].append((relative, line))
                call_count += 1
        except (OSError, UnicodeError, ValueError) as error:
            errors.append(f"{path}: {error}")

    return hashes, scanned_files, call_count, errors


def main():
    parser = argparse.ArgumentParser(
        description="Scan source/ for _hash literals and FNV-1a hash collisions."
    )
    parser.add_argument(
        "--source-dir",
        type=Path,
        default=DEFAULT_SOURCE_DIR,
        help="source directory to scan (default: source/ next to the script's project root)",
    )
    parser.add_argument(
        "--all",
        action="store_true",
        help="print the hash and locations of every distinct literal",
    )
    args = parser.parse_args()
    source_dir = args.source_dir.resolve()
    if not source_dir.is_dir():
        parser.error(f"source directory does not exist: {source_dir}")

    hashes, scanned_files, call_count, errors = scan_source(source_dir)
    collisions = {
        value: literals for value, literals in hashes.items() if len(literals) > 1
    }

    try:
        displayed_source_dir = source_dir.relative_to(PROJECT_ROOT)
    except ValueError:
        displayed_source_dir = source_dir
    print(f"Source directory: {displayed_source_dir}")
    print("File locations are relative to the source directory.")
    print(f"Scanned files: {scanned_files}")
    print(f"_hash call sites: {call_count}")
    print(f"Distinct literals: {sum(len(items) for items in hashes.values())}")
    print(f"Hash collisions: {len(collisions)}")

    if args.all:
        print("\nAll hashes:")
        for value, literals in sorted(
            hashes.items(),
            key=lambda item: min(
                spelling
                for variants in item[1].values()
                for spelling in variants
            ),
        ):
            for variants in literals.values():
                print(f"  0x{value:016X}  {', '.join(repr(item) for item in sorted(variants))}")
                for spelling, locations in sorted(variants.items()):
                    for path, line in locations:
                        print(f"    {path}:{line} ({spelling!r})")

    if collisions:
        print("\nCollision details:")
        for value, literals in sorted(collisions.items()):
            print(f"  0x{value:016X}")
            for variants in literals.values():
                print(f"    {', '.join(repr(item) for item in sorted(variants))}")
                for spelling, locations in sorted(variants.items()):
                    for path, line in locations:
                        print(f"      {path}:{line} ({spelling!r})")
    elif not errors:
        print("No collisions found.")

    if errors:
        print("\nScan errors:", file=sys.stderr)
        for error in errors:
            print(f"  {error}", file=sys.stderr)
        return 2
    return 1 if collisions else 0


if __name__ == "__main__":
    raise SystemExit(main())
