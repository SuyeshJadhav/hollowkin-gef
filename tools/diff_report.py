"""Compare the normalized C++ line streams of three standalone game repositories."""
import argparse
from collections import Counter
from difflib import SequenceMatcher
from itertools import combinations
import json
from pathlib import Path


CPP_SUFFIXES = {".cpp", ".hpp", ".h", ".inl"}
GAME_NAMES = ("platformer", "invaders", "hollowkin")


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


def build_report(platformer, invaders, hollowkin, engine, engine_dirs):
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
    engine_counts = {
        path: len(read_lines(path, ("include", "src")))
        for path in {engine, *engine_dirs.values()}
    }
    engine_lines_by_game = {name: engine_counts[engine_dirs[name]] for name in games}
    return {
        "pairs": pairs,
        "three_way": {
            "platformer_lines": platformer_lines,
            "common_all_three": common,
            "percent_of_platformer": percent(common, platformer_lines),
        },
        "engine": {
            "engine_lines": engine_counts[engine],
            **{
                f"{name}_share": percent(count, count + len(games[name]))
                for name, count in engine_lines_by_game.items()
            },
        },
        "engine_lines_by_game": engine_lines_by_game,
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
    print("\n| Platformer lines | Normalized line-text overlap (unordered), all three "
          "| Normalized line-text overlap (unordered), % of platformer |")
    print("|---:|---:|---:|")
    print(f"| {three['platformer_lines']} | {three['common_all_three']} "
          f"| {three['percent_of_platformer']:.2f}% |")
    print("\nThis counts identical normalized line text irrespective of order and includes many "
          "lines that are only `}` or `};`, so it does not measure reused logic.")

    engine = report["engine"]
    print("\n| Game | Pinned engine lines | Engine share of combined source |")
    print("|---|---:|---:|")
    for name, count in report["engine_lines_by_game"].items():
        print(f"| {name.title()} | {count} | {engine[f'{name}_share']:.2f}% |")


def main():
    here = Path(__file__).resolve().parents[1]
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--engine", type=Path, required=True, help="default GEF engine checkout")
    for name in GAME_NAMES:
        parser.add_argument(f"--engine-{name}", type=Path,
                            help=f"{name} engine checkout (defaults to --engine)")
    parser.add_argument("--platformer", type=Path, default=here.parent / "robot-factory-escape",
                        help="platformer repository (default: sibling robot-factory-escape)")
    parser.add_argument("--invaders", type=Path, default=here.parent / "space-invaders-gef",
                        help="Space Invaders repository (default: sibling space-invaders-gef)")
    parser.add_argument("--hollowkin", type=Path, default=here,
                        help="Hollowkin repository (default: this repository)")
    parser.add_argument("--json", type=Path, help="write the same metrics as JSON")
    args = parser.parse_args()
    for name in ("engine", *GAME_NAMES):
        if not getattr(args, name).is_dir():
            parser.error(f"{name} directory does not exist: {getattr(args, name)}")

    engine_dirs = {}
    for name in GAME_NAMES:
        path = getattr(args, f"engine_{name}") or args.engine
        if not path.is_dir():
            parser.error(f"--engine-{name} directory does not exist: {path}")
        engine_dirs[name] = path
    for label, path in (("--engine", args.engine),
                        *((f"--engine-{name}", engine_dirs[name]) for name in GAME_NAMES)):
        if not read_lines(path, ("include", "src")):
            parser.error(f"{label}: no countable source under include/ or src/ in {path}")

    report = build_report(args.platformer, args.invaders, args.hollowkin, args.engine, engine_dirs)
    print_markdown(report)
    if args.json is not None:
        args.json.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
