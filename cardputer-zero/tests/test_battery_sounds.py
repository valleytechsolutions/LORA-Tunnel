"""Battery gauge and shared speaker cue regressions."""
from pathlib import Path
import tempfile
import unittest
import wave

from lora_tunnel_zero.sounds import CUES, detection_cue, notes, write_wav
from lora_tunnel_zero.ui.app import battery_percent


class HardwareFeedbackTests(unittest.TestCase):
    def test_gauge_requires_a_present_battery_with_valid_capacity(self):
        with tempfile.TemporaryDirectory() as tmp:
            supplies = Path(tmp)
            usb = supplies / "usb"
            usb.mkdir()
            (usb / "type").write_text("USB")
            (usb / "capacity").write_text("100")
            self.assertIsNone(battery_percent(supplies))
            cell = supplies / "BAT0"
            cell.mkdir()
            (cell / "type").write_text("Battery")
            for raw, expected in (("0", 0), ("67", 67), ("100", 100), ("101", None), ("unavailable", None)):
                (cell / "capacity").write_text(raw)
                self.assertEqual(battery_percent(supplies), expected)
            (cell / "capacity").write_text("58")
            (cell / "present").write_text("0")
            self.assertIsNone(battery_percent(supplies))

    def test_siren_and_all_dragon_scores_render(self):
        self.assertEqual(detection_cue({"category": "axon", "vendor": "TASER"}), "Axon")
        self.assertEqual(detection_cue({"category": "axon", "evidence": "Body camera"}), "BodyCamera")
        self.assertEqual(detection_cue({"category": "camera", "evidence": "Axon"}), "Camera")
        self.assertEqual([hz for hz, _ in notes("Axon")], [880, 1760, 880, 1760, 0, 880, 1760, 880])
        originals = {score.split(":")[0] for _, _, score in CUES.values()}
        self.assertTrue(set("Wifi BLE Flock Axon Glasses Pineapple Pwn Nyan Hale FindMy Serial Flipper "
                            "Biscuit SmartTag Raven Google Tile Ring Camera ALPR Drone Beacon Disconnect "
                            "Conflict Burst Fox".split()) <= originals)
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "cue.wav"
            for cue in CUES:
                with self.subTest(cue=cue):
                    write_wav(path, cue)
                    with wave.open(str(path)) as out:
                        self.assertEqual(out.getnchannels(), 1)
                        self.assertTrue(0 < out.getnframes() <= out.getframerate())
                        self.assertTrue(any(out.readframes(out.getnframes())))
