"""Render the shared built-in alert scores for the CardputerZero ALSA output."""
import math
from pathlib import Path
import re
import shutil
import struct
import subprocess
import tempfile
import threading
import wave

_catalog = Path(__file__).with_name("alert_catalog.def")
if not _catalog.is_file():  # Source checkout; the Debian package carries its own copy.
    _catalog = Path(__file__).resolve().parents[2] / "include" / _catalog.name
CUES = {key: (label, int(rank), score) for key, label, rank, score in re.findall(
    r'^TUNNEL_CUE\((\w+), "([^"]+)", (\d+), "([^"]+)"\)$', _catalog.read_text(), re.MULTILINE)}

def detection_cue(result):
    category = result.get("category")
    evidence = (result.get("vendor", "") + " " + result.get("evidence", "")).lower()
    if category == "axon":
        return "Axon" if "axon" in evidence or "taser" in evidence else "BodyCamera"
    variants = {
        "tracker": (("samsung", "SmartTag"), ("smarttag", "SmartTag"), ("tile", "Tile"), ("find hub", "FindHub")),
        "hacker": (("pineapple", "Pineapple"), ("nyan", "Nyan"), ("halehound", "Hale"), ("flipper", "Flipper"),
                   ("pwnagotchi", "Pwnagotchi"), ("biscuit", "Biscuit")),
    }
    for word, cue in variants.get(category, ()):
        if word in evidence:
            return cue
    return {"alpr": "Alpr", "flock": "Flock", "ibeacon": "IBeacon", "ring": "Ring", "camera": "Camera",
            "drone": "Drone", "airtag": "AirTag", "tracker": "Tracker", "glasses": "Glasses",
            "raven": "Raven", "skimmer": "Skimmer", "hacker": "Hacker"}.get(category, "Custom")


def notes(cue):
    _, settings, sequence = CUES[cue][2].split(":")
    defaults = {k: int(v) for k, v in (part.split("=") for part in settings.split(","))}
    offsets = {"c": 0, "d": 2, "e": 4, "f": 5, "g": 7, "a": 9, "b": 11}
    for token in sequence.split(","):
        den, note, sharp, octave = re.fullmatch(r"(\d*)([a-gp])(#?)(\d?)", token).groups()
        duration_ms = 240000 // defaults["b"] // int(den or defaults["d"])
        hz = 0
        if note != "p":
            midi = (int(octave or defaults["o"]) + 1) * 12 + offsets[note] + bool(sharp)
            hz = round(440 * 2 ** ((midi - 69) / 12))
        yield hz, duration_ms


def write_wav(path, cue):
    rate = 16000
    frames = bytearray()
    for hz, ms in notes(cue):
        count = rate * ms // 1000
        gate = rate * (ms * 85 // 100) // 1000 if hz else 0
        for i in range(gate):
            envelope = min(1, i / 32, (gate - i) / 32)
            frames.extend(struct.pack("<h", round(10000 * envelope * math.sin(2 * math.pi * hz * i / rate))))
        frames.extend(bytes(2 * (count - gate)))
    with wave.open(str(path), "wb") as out:
        out.setparams((1, 2, rate, 0, "NONE", "not compressed"))
        out.writeframes(frames)


class AlertSound:
    def __init__(self):
        self.player = shutil.which("aplay")
        self.cache = None
        self.process = None
        self.priority = 0
        self.lock = threading.Lock()

    def play(self, cue, preview=False):
        if not self.player or cue not in CUES:
            return False
        with self.lock:
            try:
                priority = CUES[cue][1]
                if self.process is not None and self.process.poll() is None:
                    if not preview and priority <= self.priority:
                        return False
                    self.process.terminate()
                    self.process.wait(timeout=0.25)
                if self.cache is None:
                    self.cache = tempfile.TemporaryDirectory(prefix="lora-tunnel-sounds-")
                path = Path(self.cache.name) / (cue + ".wav")
                if not path.exists():
                    write_wav(path, cue)
                self.process = subprocess.Popen([self.player, "-q", str(path)], stdout=subprocess.DEVNULL,
                                                stderr=subprocess.DEVNULL)
                self.priority = priority
                return True
            except (OSError, subprocess.TimeoutExpired):
                return False
