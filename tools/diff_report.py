"""Compare the normalized C++ line streams of three standalone game repositories."""
import argparse
from collections import Counter
from difflib import SequenceMatcher
from itertools import combinations
import json
from pathlib import Path


CPP_SUFFIXES = {".cpp", ".hpp", ".h", ".inl"}


def read_lines(root, directories, excluded=()):
    ignored = {root / directory for directory in excluded}
    files = (
        path
        for directory in directories
        for path in (root / directory).rglob("*")
        if path.suffix in CPP_SUFFIXES and path.is_file()
        and ignored.isdisjoint(path.parents)
    )
    lines = []
    for path in sorted(files, key=lambda item: item.relative_to(root).as_posix()):
        with path.open(encoding="utf-8") as source:
            for line in source:
                line = line.strip()
                if line:
                    lines.append(line)
    return lines


def percent(part, total):
    return round(100 * part / total, 2) if total else 0.0


def compare(old, new):
    matched = sum(block.size for block in SequenceMatcher(
        None, old, new, autojunk=False
    ).get_matching_blocks())
    deleted = len(old) - matched
    added = len(new) - matched
    return {
        "old_lines": len(old),
        "new_lines": len(new),
        "matched": matched,
        "deleted": deleted,
        "added": added,
        "percent_different": percent(deleted + added, len(old) + len(new)),
        "multiset_matched": sum((Counter(old) & Counter(new)).values()),
    }


def build_report(platformer, invaders, hollowkin, engine):
    games = {
        "platformer": read_lines(platformer, ("src", "include/robot_factory_escape"),
                                 ("src/space_invaders", "src/hollowkin")),
        "invaders": read_lines(invaders, ("src/space_invaders", "include/space_invaders")),
        "hollowkin": read_lines(hollowkin, ("src/hollowkin", "include/hollowkin")),
    }
    pairs = {
        f"{old}_vs_{new}": compare(games[old], games[new])
        for old, new in combinations(games, 2)
    }
    platformer, invaders, hollowkin = (Counter(lines) for lines in games.values())
    common = sum((platformer & invaders & hollowkin).values())
    platformer_lines = len(games["platformer"])
    engine_lines = len(read_lines(engine, ("include", "src")))
    return {
        "pairs": pairs,
        "three_way": {
            "platformer_lines": platformer_lines,
            "common_all_three": common,
            "percent_of_platformer": percent(common, platformer_lines),
        },
        "engine": {
            "engine_lines": engine_lines,
            **{
                f"{name}_share": percent(engine_lines, engine_lines + len(lines))
                for name, lines in games.items()
            },
        },
    }


def print_markdown(report):
    print("| Pair | Old lines | New lines | Matched | Deleted | Added | Different | Multiset matched |")
    print("|---|---:|---:|---:|---:|---:|---:|---:|")
    for name, row in report["pairs"].items():
        old, new = name.split("_vs_")
        print(
            f"| {old.title()} vs {new.title()} | {row['old_lines']} | {row['new_lines']} "
            f"| {row['matched']} | {row['deleted']} | {row['added']} "
            f"| {row['percent_different']:.2f}% | {row['multiset_matched']} |"
        )

    three = report["three_way"]
    print("\n| Platformer lines | Common to all three | Share of platformer |")
    print("|---:|---:|---:|")
    print(f"| {three['platformer_lines']} | {three['common_all_three']} "
          f"| {three['percent_of_platformer']:.2f}% |")

    engine = report["engine"]
    print("\n| Engine lines | Engine share with Platformer | With Invaders | With Hollowkin |")
    print("|---:|---:|---:|---:|")
    print(f"| {engine['engine_lines']} | {engine['platformer_share']:.2f}% "
          f"| {engine['invaders_share']:.2f}% | {engine['hollowkin_share']:.2f}% |")


def main():
    here = Path(__file__).resolve().parents[1]
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--engine", type=Path, required=True, help="GEF engine checkout")
    parser.add_argument("--platformer", type=Path, default=here.parent / "robot-factory-escape",
                        help="platformer repository (default: sibling robot-factory-escape)")
    parser.add_argument("--invaders", type=Path, default=here.parent / "space-invaders-gef",
                        help="Space Invaders repository (default: sibling space-invaders-gef)")
    parser.add_argument("--hollowkin", type=Path, default=here,
                        help="Hollowkin repository (default: this repository)")
    parser.add_argument("--json", type=Path, help="write the same metrics as JSON")
    args = parser.parse_args()
    for name in ("engine", "platformer", "invaders", "hollowkin"):
        if not getattr(args, name).is_dir():
            parser.error(f"{name} directory does not exist: {getattr(args, name)}")

    report = build_report(args.platformer, args.invaders, args.hollowkin, args.engine)
    print_markdown(report)
    if args.json is not None:
        args.json.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
