"""Every guest address a plugin hooks must be listed in game.toml.

The recompiler emits a hook point only for listed functions and instructions.
Registering any other address succeeds and then never fires, in silence.
Addresses past the main program belong to disc overlays, which this list does
not cover; they are counted but not checked.
"""
import re
import sys
import tomllib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def find(value, key):
    if isinstance(value, dict):
        for name, item in value.items():
            if name == key:
                yield from (int(str(entry), 0) & 0x1FFFFFFF for entry in item)
            else:
                yield from find(item, key)


def find_one(value, key):
    for name, item in value.items():
        if name == key:
            yield int(str(item), 0)
        elif isinstance(item, dict):
            yield from find_one(item, key)


def main() -> int:
    config = tomllib.loads((ROOT / "game.toml").read_text(encoding="utf-8"))
    functions = set(find(config, "mod_function_entry_funcs"))
    instructions = set(find(config, "mod_instruction_sites"))
    call = re.compile(r"psx_mod_register_(function_entry|function_filter|instruction)_plugin\s*\(\s*"
                      r"[^,()]+,\s*(0x[0-9A-Fa-f]{8})u?\s*,")
    start = next(find_one(config, "load_address")) & 0x1FFFFFFF
    end = start + next(find_one(config, "text_size"))
    seen, overlay, missing = 0, 0, []
    for source in sorted((ROOT / "src" / "mods").glob("*.c*")):
        text = source.read_text(encoding="utf-8", errors="replace")
        for match in call.finditer(text):
            seen += 1
            address = int(match[2], 16) & 0x1FFFFFFF
            if not start <= address < end:
                overlay += 1
            elif address not in (instructions if match[1] == "instruction" else functions):
                missing.append(f"{source.name}:{text.count(chr(10), 0, match.start()) + 1} {match[1]} {match[2]}")
    if not seen:
        missing.append("no literal hook registrations found; update this test")
    print(f"{seen} literal hook registrations, {overlay} in disc overlays")
    print("\n".join("not in game.toml: " + item for item in missing), end="\n" if missing else "")
    return bool(missing)


if __name__ == "__main__":
    sys.exit(main())
