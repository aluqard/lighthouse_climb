# SPDX-License-Identifier: Apache-2.0
"""Build and run the rule tests with the host compiler: python tests/run_tests.py"""
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
GAME = ROOT / "components/app_game"
BUTTONS = ROOT / "components/app_buttons"
VIEW = ROOT / "components/app_game_view"
FEEDBACK = ROOT / "components/app_feedback"
MATH = ROOT / "components/app_math"
STORE = ROOT / "components/app_store"
RULES = [GAME / "app_game.c", GAME / "app_lantern.c", GAME / "app_race.c", GAME / "app_stairs.c"]
SCREENS = [VIEW / "app_game_view.c", VIEW / "app_gfx.c", VIEW / "app_tower.c", VIEW / "app_view_lantern.c",
           VIEW / "app_view_parts.c", VIEW / "app_view_race.c", VIEW / "app_view_play.c", VIEW / "app_view_screens.c",
           VIEW / "app_view_touch.c", VIEW / "art_data.c", *RULES]
SUITES = {
    "test_math": [],
    "test_button_filter": [BUTTONS / "app_button_filter.c"],
    "test_button_light": [BUTTONS / "app_button_filter.c", BUTTONS / "app_button_light.c"],
    "test_stairs": [GAME / "app_stairs.c"],
    "test_app_game": RULES,
    "test_lantern": RULES,
    "test_challenge": RULES,
    "test_gfx": [VIEW / "app_gfx.c", VIEW / "art_data.c"],
    "test_tower": [VIEW / "app_tower.c", VIEW / "app_gfx.c", VIEW / "art_data.c"],
    "test_view": SCREENS,
    "test_view_lantern": SCREENS,
    "test_view_challenge": SCREENS,
    "test_home": SCREENS,
    "test_touch": SCREENS,
    "test_languages": SCREENS,
    "test_cues": [FEEDBACK / "app_cues.c"],
    "test_store_upgrade": [STORE / "app_store_upgrade.c"],
}


def run_suite(compiler: str, output: Path, name: str, sources: list) -> tuple[bool, str]:
    program = output / f"{name}.exe"
    subprocess.run([compiler, "-std=c11", "-O1", "-Wall", "-Wextra", "-Werror",
                    "-I", GAME / "include", "-I", GAME / "private", "-I", BUTTONS / "private",
                    "-I", VIEW / "include", "-I", VIEW / "private", "-I", STORE / "private",
                    "-I", FEEDBACK / "private", "-I", MATH / "include",
                    ROOT / "tests" / f"{name}.c", *sources, "-lm", "-o", program], check=True)
    done = subprocess.run([program], timeout=60, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    return done.returncode == 0, done.stdout.decode("utf-8", "replace")


def main() -> int:
    compiler = shutil.which("gcc") or shutil.which("clang") or shutil.which("cc")
    if not compiler:
        sys.exit("a host C compiler is required")
    output = ROOT / "build-test"
    output.mkdir(exist_ok=True)
    failed = 0
    with ThreadPoolExecutor(4) as pool:
        for passed, text in pool.map(lambda suite: run_suite(compiler, output, *suite), SUITES.items()):
            print(text, end="")
            failed += not passed
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
