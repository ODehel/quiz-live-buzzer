#!/usr/bin/env python3
"""Vérifie que scripts/generate-system-sounds.py produit les dix WAV attendus par le lecteur du buzzer.

Usage : python3 scripts/test_generate_system_sounds.py   (aucune dépendance)
"""
import importlib.util
import os
import struct
import tempfile
import unittest
import wave

SCRIPTS = os.path.dirname(os.path.abspath(__file__))
SPEC = importlib.util.spec_from_file_location("generate_system_sounds", os.path.join(SCRIPTS, "generate-system-sounds.py"))
GEN = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(GEN)

# Catalogue de US-018, casse exacte (US-FW-021 CA-1).
CATALOGUE = {
    "BUZZ_PRESSED", "BUZZ_LOCKED", "BUZZ_INVALIDATED", "CORRECT_ANSWER", "WRONG_ANSWER",
    "TIMER_END", "GAME_START", "GAME_END", "WAITING", "SUSPENSE",
}


def read_wav(path):
    with wave.open(path, "rb") as f:
        params = (f.getnchannels(), f.getsampwidth(), f.getframerate(), f.getcomptype())
        frames = f.readframes(f.getnframes())
    return params, struct.unpack("<%dh" % (len(frames) // 2), frames)


class SystemSoundsTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.dir = tempfile.TemporaryDirectory()
        cls.paths = GEN.generate(cls.dir.name)

    @classmethod
    def tearDownClass(cls):
        cls.dir.cleanup()

    def test_writes_one_wav_per_sound_id_of_the_catalogue(self):
        names = {os.path.basename(p) for p in self.paths}
        self.assertEqual({sound_id + ".wav" for sound_id in CATALOGUE}, names)
        self.assertEqual(names, set(os.listdir(self.dir.name)))

    def test_format_is_pcm_16_bit_mono_16_khz(self):
        for path in self.paths:
            params, _ = read_wav(path)
            self.assertEqual((1, 2, 16000, "NONE"), params, path)

    def test_each_sound_lasts_between_a_tenth_and_one_and_a_half_seconds(self):
        for path in self.paths:
            _, samples = read_wav(path)
            self.assertGreaterEqual(len(samples), 1600, path)
            self.assertLessEqual(len(samples), 24000, path)

    def test_each_sound_is_audible_but_below_full_scale(self):
        for path in self.paths:
            _, samples = read_wav(path)
            peak = max(abs(s) for s in samples)
            self.assertGreater(peak, 3000, path)
            self.assertLessEqual(peak, round(GEN.PEAK * 32767), path)

    def test_each_sound_starts_and_ends_without_a_click(self):
        for path in self.paths:
            _, samples = read_wav(path)
            self.assertLess(abs(samples[0]), 800, path)
            self.assertLess(abs(samples[-1]), 800, path)

    def test_sounds_are_all_different(self):
        contents = set()
        for path in self.paths:
            with open(path, "rb") as f:
                contents.add(f.read())
        self.assertEqual(len(CATALOGUE), len(contents))

    def test_output_is_deterministic(self):
        with tempfile.TemporaryDirectory() as other:
            for path in GEN.generate(other):
                with open(path, "rb") as a, open(os.path.join(self.dir.name, os.path.basename(path)), "rb") as b:
                    self.assertEqual(b.read(), a.read(), path)

    def test_total_size_fits_the_budget_of_the_data_partition(self):
        total = sum(os.path.getsize(p) for p in self.paths)
        self.assertLess(total, 480 * 1024)


if __name__ == "__main__":
    unittest.main()
