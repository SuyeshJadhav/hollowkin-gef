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


def report(root, script):
    output = root / "report.json"
    result = subprocess.run(
        [sys.executable, str(script), "--engine", str(root / "engine"),
         "--platformer", str(root / "plat"), "--invaders", str(root / "inv"),
         "--hollowkin", str(root / "hk"), "--json", str(output)],
        cwd=root, capture_output=True, text=True,
    )
    require(result.returncode == 0, f"exit {result.returncode}: {result.stderr}")
    require("| Platformer vs Invaders |" in result.stdout, "missing Markdown pair row")
    return json.loads(output.read_text(encoding="utf-8"))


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

        actual = report(root, script)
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

        write(root, "plat/include/robot_factory_escape/a.hpp", "int a;\n")
        write(root, "plat/src/app/game.cpp", "int b;\n")
        write(root, "inv/include/space_invaders/b.h", "int b;\n")
        write(root, "inv/src/space_invaders/w.cpp", "int a;\n")
        pairs = report(root, script)["pairs"]
        require(pairs["platformer_vs_hollowkin"]["matched"] == 2,
                "include/ must sort before src/")
        reordered = pairs["platformer_vs_invaders"]
        require(reordered["matched"] == 1 and reordered["multiset_matched"] == 2,
                f"reordered lines: {reordered}")


if __name__ == "__main__":
    main()
