"""Check the diff report against small, hand-counted C++ trees."""
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile


def require(condition, message):
    if not condition:
        print(f"diff_report: {message}", file=sys.stderr)
        sys.exit(1)


def write(root, relative, content):
    path = root / relative
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(content, encoding="utf-8")


def report(root, script, *engine_options):
    output = root / "report.json"
    result = subprocess.run(
        [sys.executable, str(script), "--engine", str(root / "engine"),
         "--platformer", str(root / "plat"), "--invaders", str(root / "inv"),
         "--hollowkin", str(root / "hk"), "--json", str(output), *engine_options],
        cwd=root, capture_output=True, text=True,
    )
    require(result.returncode == 0, f"exit {result.returncode}: {result.stderr}")
    require("| Platformer vs Invaders |" in result.stdout, "missing Markdown pair row")
    return json.loads(output.read_text(encoding="utf-8")), result.stdout


def main():
    source = Path(sys.argv[1]).resolve()
    require(source.is_file(), f"missing report script: {source}")

    with tempfile.TemporaryDirectory() as directory:
        root = Path(directory)
        script = root / "tools/diff_report.py"
        script.parent.mkdir()
        shutil.copyfile(source, script)

        write(root, "plat/src/app/game.cpp", "int a;\nint b;\n\n  int c;  \nint d;\n")
        write(root, "inv/src/space_invaders/w.cpp", "int a;\nint x;\nint c;\n")
        write(root, "hk/src/hollowkin/w.cpp", "int a;\nint b;\nint y;\n")
        write(root, "hk/src/hollowkin/readme.txt", "int q;")
        write(root, "hk/tests/hollowkin/t_tests.cpp", "int t;")
        write(root, "engine/include/engine/e.hpp", "".join(f"int e{i};\n" for i in range(6)))

        actual, _ = report(root, script)
        columns = ("old_lines", "new_lines", "matched", "deleted", "added",
                   "percent_different", "multiset_matched")
        expected_pairs = {
            "platformer_vs_invaders": (4, 3, 2, 2, 1, 42.86, 2),
            "platformer_vs_hollowkin": (4, 3, 2, 2, 1, 42.86, 2),
            "invaders_vs_hollowkin": (3, 3, 1, 2, 2, 66.67, 1),
        }
        for name, counts in expected_pairs.items():
            expected = dict(zip(columns, counts))
            require(actual["pairs"][name] == expected, f"{name}: {actual['pairs'][name]}")
        require(actual["three_way"] == {
            "platformer_lines": 4, "common_all_three": 1, "percent_of_platformer": 25.0,
        }, f"three-way: {actual['three_way']}")
        require(actual["engine"] == {
            "engine_lines": 6, "platformer_share": 60.0,
            "invaders_share": 66.67, "hollowkin_share": 66.67,
        }, f"engine: {actual['engine']}")
        require(actual["engine_lines_by_game"] == {"platformer": 6, "invaders": 6, "hollowkin": 6},
                f"default engine counts: {actual['engine_lines_by_game']}")

        write(root, "platformer-engine/include/engine/e.hpp", "int a;\nint b;\n")
        write(root, "invaders-engine/src/e.cpp", "int a;\nint b;\nint c;\n")
        write(root, "hollowkin-engine/src/e.cpp", "int a;\n")
        mixed, markdown = report(root, script, "--engine-platformer", str(root / "platformer-engine"))
        require(mixed["engine"] == {
            "engine_lines": 6, "platformer_share": 33.33,
            "invaders_share": 66.67, "hollowkin_share": 66.67,
        }, f"platformer pin with fallback: {mixed['engine']}")
        require(mixed["engine_lines_by_game"] == {"platformer": 2, "invaders": 6, "hollowkin": 6},
                f"mixed engine counts: {mixed['engine_lines_by_game']}")
        require("| Platformer | 2 | 33.33% |" in markdown, "missing pinned platformer row")
        require("normalized line-text overlap (unordered)" in markdown.lower(),
                "missing unordered overlap header")
        require("only `}` or `};`" in markdown and "does not measure reused logic" in markdown,
                "missing overlap explanation")

        pinned, _ = report(root, script, "--engine-platformer", str(root / "platformer-engine"),
                           "--engine-invaders", str(root / "invaders-engine"),
                           "--engine-hollowkin", str(root / "hollowkin-engine"))
        require(pinned["engine"] == {
            "engine_lines": 6, "platformer_share": 33.33,
            "invaders_share": 50.0, "hollowkin_share": 25.0,
        }, f"all pins: {pinned['engine']}")
        require(pinned["engine_lines_by_game"] == {"platformer": 2, "invaders": 3, "hollowkin": 1},
                f"pinned engine counts: {pinned['engine_lines_by_game']}")

        write(root, "plat/include/robot_factory_escape/a.hpp", "int a;\n")
        write(root, "plat/src/app/game.cpp", "int b;\n")
        write(root, "inv/include/space_invaders/b.h", "int b;\n")
        write(root, "inv/src/space_invaders/w.cpp", "int a;\n")
        reordered_report, _ = report(root, script)
        pairs = reordered_report["pairs"]
        require(pairs["platformer_vs_hollowkin"]["matched"] == 2,
                "include/ must sort before src/")
        reordered = pairs["platformer_vs_invaders"]
        require(reordered["matched"] == 1 and reordered["multiset_matched"] == 2,
                f"reordered lines: {reordered}")

        # An engine checkout with no countable source must be rejected, not reported as 0 lines.
        (root / "empty-engine").mkdir()
        write(root, "empty-engine/README.txt", "no sources here\n")
        for option in ("--engine-platformer", "--engine-invaders", "--engine-hollowkin"):
            bad = subprocess.run(
                [sys.executable, str(script), "--engine", str(root / "engine"),
                 "--platformer", str(root / "plat"), "--invaders", str(root / "inv"),
                 "--hollowkin", str(root / "hk"), option, str(root / "empty-engine")],
                cwd=root, capture_output=True, text=True)
            require(bad.returncode != 0 and "no countable source" in bad.stderr and not bad.stdout,
                    f"{option} with an empty engine: exit {bad.returncode} out={bad.stdout!r} err={bad.stderr!r}")
        bad = subprocess.run(
            [sys.executable, str(script), "--engine", str(root / "empty-engine"),
             "--platformer", str(root / "plat"), "--invaders", str(root / "inv"),
             "--hollowkin", str(root / "hk")], cwd=root, capture_output=True, text=True)
        require(bad.returncode != 0 and "no countable source" in bad.stderr and not bad.stdout,
                f"empty default engine: exit {bad.returncode} err={bad.stderr!r}")


if __name__ == "__main__":
    main()
