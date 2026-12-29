# SPDX-License-Identifier: Apache-2.0
"""Play Lighthouse Climb in the Engine Host through its real input path and check every screen.

Usage (from the workspace root, workspace Python):
    python projects/tidewick/tests/play_sim.py [--shots DIR]
Run `mosaico.py game prepare` first. Buttons are pressed as edges, so this
covers input, rules, view and runtime glue; storage, sound and the module
driver exist on the board only.
"""
import argparse
import sys
import tempfile
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

PROJECT = Path(__file__).resolve().parents[1]
WORKSPACE = PROJECT.parents[1]
TURN, CLIMB, HOME, MODULE = "turn", "climb", "home", "module"
HZ = 60
MODES = ("classic", "lantern", "challenge", "back")


def load_engine():
    cache = WORKSPACE / ".codex-runs/mosaico/toolchains/raylib-lite-engine"
    hosts = sorted(cache.glob("*/host/run_game.py"), key=lambda path: path.stat().st_mtime)
    if not hosts:
        raise SystemExit("Engine not prepared; run: python mosaico.py game prepare")
    sys.path.insert(0, str(hosts[-1].parent))
    import run_game
    return run_game


class Player:
    def __init__(self, engine, directory, shots, generation):
        self.engine = engine
        self.runtime = engine.GenericHostRuntime(PROJECT, Path(directory), generation)
        self.shots = shots
        self.failures = []
        self.checks = 0

    def state(self):
        return self.runtime.metadata()

    def wait(self, ticks=1, held=None):
        for _ in range(ticks):
            self.runtime.step(held == TURN, held == CLIMB, held == HOME)

    def press(self, button):
        if button == MODULE:
            self.runtime.action(5, True)
            self.runtime.action(5, False)
            self.wait()
        else:
            self.wait(1, button)
            self.wait(1)

    def start(self, mode="classic"):
        """From the title through the mode menu into a game."""
        self.press(CLIMB)
        while MODES[self.state()["row"]] != mode:
            self.press(TURN)
        self.press(CLIMB)
        if mode == "challenge":  # the chosen goal
            self.press(CLIMB)

    def miss(self):
        self.press(CLIMB if self.right_button() == TURN else TURN)

    def tap(self, x=240, y=240, finger=0):
        self.runtime.pointer(finger, x, y, True)
        self.wait()
        self.runtime.pointer(finger, x, y, False)
        self.wait()

    def right_button(self):
        state = self.state()
        return CLIMB if state["next"] == state["facing"] else TURN

    def climb_to(self, score, pause=7):
        while self.state()["phase"] == "playing" and self.state()["score"] < score:
            self.press(self.right_button())
            self.wait(pause)

    def shot(self, name):
        if self.shots:
            (self.shots / f"{name}.png").write_bytes(self.runtime.frame())
        else:
            self.runtime.frame()

    def sea_rows(self):
        """Rows of night-palette sea colors above the bottom edge, at the left border."""
        pixels, width, height = self.runtime.snapshot_rgb565()
        sea = {(c >> 19) << 11 | (c >> 10 & 63) << 5 | (c >> 3 & 31) for c in (0x0E6E7C, 0x0A5162)}
        rows = 0
        while rows < height:
            at = ((height - 1 - rows) * width + 2) * 2
            if pixels[at] | pixels[at + 1] << 8 not in sea:
                break
            rows += 1
        return rows

    def check(self, condition, text):
        self.checks += 1
        if not condition:
            self.failures.append(f"{text}: {self.state()}")


def buttons_and_ends(p):
    p.wait(30)
    p.shot("01_title")
    p.check(p.state()["phase"] == "title", "starts on the title")
    p.press(CLIMB)
    p.check(p.state()["phase"] == "modes", "right button opens the mode menu")
    p.wait(10)
    p.shot("02_modes")
    p.press(CLIMB)
    p.check(p.state()["phase"] == "playing", "right button starts")
    p.wait(20)
    p.shot("03_ready")
    gap = p.state()["gap_milli"]
    p.wait(120)
    p.check(p.state()["gap_milli"] == gap, "water waits for the first climb")

    p.wait(90, p.right_button())
    p.check(p.state()["score"] == 1, "holding a button climbs once")
    p.wait(2)
    p.climb_to(12)
    p.check(p.state()["score"] == 12, "correct buttons climb")
    p.wait(8)
    p.shot("04_playing")
    p.check(p.state()["gap_milli"] > 9000 and 4 <= p.sea_rows() <= 60, "far water shows at the bottom edge")
    p.press(p.right_button())
    p.wait(1)
    p.shot("05_mid_hop")
    p.wait(10)

    p.press(CLIMB if p.right_button() == TURN else TURN)
    p.check((p.state()["phase"], p.state()["cause"]) == ("over", "fell"), "wrong button falls")
    p.wait(10)
    p.shot("06_falling")
    p.press(CLIMB)
    p.check(p.state()["phase"] == "over", "a late press does not restart at once")
    p.wait(90)
    p.shot("07_over_new_best")
    best = p.state()["best"]
    p.check(best == 13, "first game sets the best score")

    p.press(CLIMB)
    p.check((p.state()["phase"], p.state()["score"]) == ("playing", 0), "right button plays again")
    p.climb_to(5)
    p.wait(8 * HZ)
    p.check((p.state()["phase"], p.state()["cause"]) == ("over", "tide"), "standing still is caught")
    p.check(p.state()["best"] == best, "a lower score keeps the best")
    p.shot("08_over_tide")
    p.press(TURN)
    p.check(p.state()["phase"] == "title", "left button returns to the title")
    p.wait(20)
    p.shot("09_title_best")


def freezing(p):
    p.start()
    p.climb_to(8)
    p.tap()
    frozen = p.state()
    p.check(frozen["paused"], "a tap pauses")
    p.wait(200)
    p.press(p.right_button())
    p.check((p.state()["score"], p.state()["gap_milli"]) == (frozen["score"], frozen["gap_milli"]),
            "nothing moves while paused")
    p.shot("10_paused")
    p.tap()
    p.check(p.state()["countdown"] > 2 * HZ, "resuming counts down")
    p.wait(20)
    p.shot("11_countdown")
    p.wait(3 * HZ)
    p.check(p.state()["countdown"] == 0 and p.state()["phase"] == "playing", "the game goes on")

    before = p.state()["score"]
    p.press(MODULE)
    p.check(p.state()["module"] is False, "unplugging is noticed")
    p.wait(300)
    p.shot("12_no_module_playing")
    p.check((p.state()["phase"], p.state()["score"]) == ("playing", before), "unplugging keeps the game")
    p.press(MODULE)
    p.check(p.state()["countdown"] > 2 * HZ, "plugging in counts down")
    p.wait(3 * HZ + 5)
    p.climb_to(before + 4)
    p.check(p.state()["score"] == before + 4, "buttons work after plugging in again")


def long_climb(p):
    """One game through both beacons, every palette and several big waves."""
    p.start()
    waves, slowest = set(), 0.0
    shots = {48: "20_before_beacon", 50: "21_beacon", 130: "23_kelp", 205: "24_aurora",
             250: "25_beacon_250", 330: "26_dawn", 401: "27_night_again"}
    seen_wave = False
    while p.state()["phase"] == "playing" and p.state()["score"] < 1000:
        p.press(p.right_button())
        p.wait(6)
        state = p.state()
        waves.add(state["wave"])
        if state["score"] in shots:
            p.wait(5)
            p.shot(shots[state["score"]])
        if state["wave"] == "surge" and not seen_wave:
            seen_wave = True
            p.wait(20)
            p.shot("22_big_wave")
        elif state["score"] % 9 == 0:
            p.shot("last")
        slowest = max(slowest, p.state()["host_render_ms"])
    p.check(p.state()["score"] == 1000, "7.5 presses a second survive 1000 steps")
    p.check(waves == {"calm", "warning", "surge", "ebb"}, f"all wave stages appear {waves}")
    print(f"slowest frame on this PC: {slowest:.1f} ms")


def settings(p):
    p.press(TURN)
    p.check((p.state()["phase"], p.state()["item"]) == ("settings", "difficulty"), "left button opens the settings")
    p.wait(20)
    p.shot("40_settings")
    p.press(CLIMB)
    p.check(p.state()["difficulty"] == "rough", "right button changes the difficulty")
    p.press(TURN)
    p.press(CLIMB)
    p.check((p.state()["item"], p.state()["volume"]) == ("volume", 0), "volume wraps to off")
    p.wait(20)
    p.shot("41_settings_silent")
    p.press(TURN)
    p.press(CLIMB)
    p.press(CLIMB)
    p.check((p.state()["item"], p.state()["brightness"]) == ("brightness", 2), "brightness wraps to its lowest level")
    p.press(MODULE)
    p.press(CLIMB)
    p.press(MODULE)
    p.check((p.state()["phase"], p.state()["brightness"]) == ("settings", 2), "unplugging keeps the settings open")
    p.press(TURN)
    for language in ("en", "zh", "ja", "ko"):
        p.press(CLIMB)
        p.wait(5)
        p.shot(f"44_settings_{language}")
        p.check((p.state()["item"], p.state()["language"]) == ("language", language), f"the language changes to {language}")
    p.press(TURN)
    p.wait(20)
    p.shot("42_settings_back")
    p.press(CLIMB)
    p.check(p.state()["phase"] == "title", "back returns to the title")
    p.wait(30)
    p.shot("43_title_rough")
    p.start()
    p.climb_to(20)
    p.check((p.state()["phase"], p.state()["score"]) == ("playing", 20), "the game starts at the chosen difficulty")


def gentle_hint(p):
    """A player who only follows the hint climbs; harder games give none."""
    p.start()
    p.check((p.state()["difficulty"], p.state()["hint"]) == ("normal", "none"), "no hint at normal difficulty")
    p.press(CLIMB if p.right_button() == TURN else TURN)
    p.wait(90)
    p.press(TURN)
    p.press(TURN)
    p.press(CLIMB)
    p.press(CLIMB)
    p.check((p.state()["difficulty"], p.state()["hint"]) == ("gentle", "none"), "no hint in the settings")
    while p.state()["item"] != "back":
        p.press(TURN)
    p.press(CLIMB)
    p.check((p.state()["phase"], p.state()["hint"]) == ("title", "none"), "no hint on the title")
    p.start()
    seen = set()
    while p.state()["phase"] == "playing" and p.state()["score"] < 60:
        hint = p.state()["hint"]
        if hint == "none":
            break
        seen.add(hint)
        p.press(hint)
        p.wait(7)
    p.check(p.state()["score"] == 60 and seen == {TURN, CLIMB}, "following the hint climbs")
    p.tap()
    p.check(p.state()["paused"] and p.state()["hint"] == "none", "no hint while paused")


def lantern(p):
    """Lives, candles, stages and healing through the real input path."""
    p.start("lantern")
    p.check((p.state()["mode"], p.state()["lives"]) == ("lantern", 3), "the lantern mode starts with three lives")
    p.climb_to(10)
    p.miss()
    p.check((p.state()["phase"], p.state()["lives"], p.state()["score"]) == ("playing", 2, 10), "a miss costs a life")
    p.press(p.right_button())
    p.check(p.state()["score"] == 10, "a stumbled Wick does not move")
    p.wait(70)
    candle, lights = p.state()["candle"], []
    while p.state()["phase"] == "playing" and p.state()["score"] < 450:
        p.press(p.right_button())
        p.wait(6)
        state = p.state()
        if state["candle"] != candle:
            candle = state["candle"]
            lights.append(state["light_milli"])
            p.shot("last_pickup")
        if state["score"] == 100:
            p.check((state["lives"], state["stage"]) == (3, 3), "step 100 heals a life in stage 3")
    p.check((p.state()["score"], p.state()["stage"]) == (450, 5), "7.5 presses a second survive stage 5")
    p.check(len(lights) >= 10 and min(lights) > 950, f"every candle fills the light {lights}")
    p.wait(20 * HZ)
    p.check((p.state()["phase"], p.state()["lives"], p.state()["best"]) == ("over", 0, 450), "standing still ends it")
    p.press(CLIMB)
    p.check((p.state()["mode"], p.state()["lives"]) == ("lantern", 3), "playing again keeps the mode")
    p.wait(5)
    p.shot("50_lantern")


def challenge(p):
    """Three races for 200 steps: a slow one, a fast one against its ghost, and one given up."""
    p.start("challenge")
    p.check((p.state()["mode"], p.state()["goal"], p.state()["rival_steps"]) == ("challenge", 200, 0), "a first race")
    p.climb_to(20)
    clock = p.state()["race"]
    p.miss()
    p.press(p.right_button())
    p.check((p.state()["phase"], p.state()["score"]) == ("playing", 20), "a miss stops Wick")
    p.wait(2 * HZ)
    p.check(p.state()["stun"] == 0 and p.state()["race"] >= clock + 2 * HZ, "for two seconds of the race")
    p.climb_to(200)
    p.check((p.state()["phase"], p.state()["cause"]) == ("over", "arrived"), "the goal ends the race")
    slow = p.state()["race"]
    p.wait(90)
    p.shot("60_first_result")

    p.press(CLIMB)
    p.check((p.state()["rival_steps"], p.state()["rival_ticks"]) == (200, slow), "the run became the ghost")
    p.climb_to(20)
    p.wait(3)
    p.shot("61_ghost_beside")
    p.climb_to(100, pause=4)
    p.check(20 < p.state()["ghost"] < 80, "the ghost falls behind")
    p.shot("62_ghost_behind")
    p.climb_to(200, pause=4)
    fast = p.state()["race"]
    p.check(p.state()["cause"] == "arrived" and fast < slow, "a faster race")
    p.wait(90)
    p.shot("63_faster")

    p.press(CLIMB)
    p.check(p.state()["rival_ticks"] == fast, "the faster run is the new ghost")
    p.climb_to(30, pause=15)
    p.shot("64_ghost_ahead")
    p.check(p.state()["ghost"] > 60, "the ghost runs ahead")
    p.tap()
    p.press(TURN)
    p.check((p.state()["phase"], p.state()["cause"]) == ("over", "quit"), "a paused race can be given up")
    p.wait(90)
    p.press(CLIMB)
    p.check(p.state()["rival_ticks"] == fast, "a race given up keeps the ghost")


def home(p):
    """The AI button opens the settings, which during a game also lead to the title."""
    p.press(HOME)
    p.check((p.state()["phase"], p.state()["item"]) == ("settings", "difficulty"), "the button opens the settings")
    p.press(HOME)
    p.check(p.state()["phase"] == "title", "and closes them")
    for presses, phase in (((TURN,), "settings"), ((CLIMB,), "modes")):
        for button in presses:
            p.press(button)
        p.check(p.state()["phase"] == phase, "a menu opens")
        p.press(HOME)
        p.check(p.state()["phase"] == "title", "home closes it")
    p.start()
    p.climb_to(12)
    p.press(HOME)
    p.check(p.state()["settings_open"] and p.state()["paused"], "the settings open over a game")
    p.wait(60)
    p.shot("70_settings_in_game")
    volume = p.state()["volume"]
    p.press(CLIMB)
    p.check(p.state()["volume"] == (volume + 1) % 6 and p.state()["score"] == 12, "a setting changes, the game waits")
    p.press(HOME)
    p.check(not p.state()["settings_open"] and p.state()["countdown"] > 0, "the button goes on after a countdown")
    p.wait(3 * HZ)
    p.climb_to(15)
    p.press(HOME)
    p.wait(60)
    while p.state()["item"] != "leave":
        p.press(TURN)
    p.shot("72_leave")
    p.press(CLIMB)
    p.check((p.state()["phase"], p.state()["best"]) == ("title", 15), "main menu leaves with the record kept")
    p.shot("71_title_after_leaving")
    p.start()
    p.check((p.state()["phase"], p.state()["score"]) == ("playing", 0), "a new game starts")


def touch(p):
    """Everything without the button module."""
    p.press(MODULE)
    p.wait(10)
    p.shot("30_title_touch")
    p.tap(110, 440)
    volume = p.state()["volume"]
    p.tap(300, 176)
    p.check((p.state()["phase"], p.state()["volume"]) == ("settings", (volume + 1) % 6), "a touched setting changes")
    p.tap(100, 362)
    p.tap(370, 440)
    p.check(p.state()["phase"] == "modes", "the drawn keys work")
    p.tap(200, 114)
    p.check((p.state()["phase"], p.state()["mode"]) == ("playing", "classic"), "a touched mode starts")
    p.wait(20)
    p.shot("31_start_touch")
    for step in range(20):
        p.tap(100 if p.right_button() == TURN else 400, 60 + 20 * step)
        p.wait(6)
    p.check(p.state()["score"] == 20, "either half of the screen climbs")
    p.shot("32_play_touch")

    # Thumbs overlap: the second one lands before the first one leaves.
    for finger in range(12):
        x = 100 if p.right_button() == TURN else 400
        p.runtime.pointer(finger % 2, x, 300, True)
        p.wait(2)
        p.runtime.pointer(1 - finger % 2, 0, 0, False)
        p.runtime.pointer(finger % 2, x + 3, 302, True)
        p.wait(4)
    p.check(p.state()["score"] == 32, "every new finger counts once")
    p.runtime.pointer(1, 0, 0, False)

    p.press(HOME)
    p.wait(60)
    p.check(p.state()["settings_open"], "the AI button works without the module")
    p.tap(300, 362)
    p.check(not p.state()["paused"] and p.state()["countdown"] > 0, "touching the last row goes on")
    p.press(MODULE)
    p.wait(3 * HZ + 5)
    score = p.state()["score"]
    p.press(p.right_button())
    p.check(p.state()["score"] == score + 1, "plugging in makes the buttons work")
    p.press(MODULE)
    p.check(p.state()["unplugged"], "unplugging pauses")
    p.wait(5)
    p.shot("33_unplugged")
    p.tap()
    p.wait(3 * HZ + 5)
    p.tap(100 if p.right_button() == TURN else 400)
    p.check(p.state()["score"] == score + 2, "and a touch goes on without it")


PARTS = (buttons_and_ends, freezing, long_climb, settings, gentle_hint, lantern, challenge, home, touch)


def run(number, shots):
    engine = load_engine()
    part = PARTS[number]
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as directory:
        player = Player(engine, directory, shots, number)
        part(player)
        player.runtime.close()
    lines = [f"FAILED {part.__name__}: {failure[:420]}" for failure in player.failures]
    return [*lines, f"{part.__name__}: {player.checks} checks, {len(lines)} failed"], len(lines)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--shots", type=Path)
    options = parser.parse_args()
    if options.shots:
        options.shots.mkdir(parents=True, exist_ok=True)
    failed = 0
    with ProcessPoolExecutor(len(PARTS)) as pool:
        for lines, count in pool.map(run, range(len(PARTS)), [options.shots] * len(PARTS)):
            print("\n".join(lines))
            failed += count
    return 1 if failed else 0


if __name__ == "__main__":
    raise SystemExit(main())
