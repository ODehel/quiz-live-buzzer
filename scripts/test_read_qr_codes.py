#!/usr/bin/env python3
"""Vérifie que scripts/read-qr-codes.py relit les QR des écrans rendus du buzzer et exige la chaîne attendue, octet pour octet, dans la version attendue (US-FW-022 CA-6).

Usage : python3 scripts/test_read_qr_codes.py   (dépendances : scripts/requirements-read-qr-codes.txt)
Les tests écrivent des PNG temporaires : le script prend son dossier de rendus et sa table d'attentes en paramètre.
"""
import contextlib
import importlib.util
import io
import os
import tempfile
import unittest

import zxingcpp
from PIL import Image

SCRIPTS = os.path.dirname(os.path.abspath(__file__))
SPEC = importlib.util.spec_from_file_location("read_qr_codes", os.path.join(SCRIPTS, "read-qr-codes.py"))
READ = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(READ)

WIFI = "WIFI:T:WPA;S:BuzzOLive-7A3F;P:k7mq2xw9rt4p;;"


class ReadQrCodesTestCase(unittest.TestCase):
    def setUp(self):
        self.dir = tempfile.TemporaryDirectory()
        self.addCleanup(self.dir.cleanup)
        self.renders = self.dir.name

    def write_screen(self, name, qr_text=None, scale=8):
        """Un écran de 800 × 480 au fond violet, avec, si `qr_text` est donné, son QR (niveau bas, `scale` px par module, marge blanche de 4 modules) à la place de la carte de D6."""
        screen = Image.new("RGB", (800, 480), (42, 21, 120))
        if qr_text is not None:
            barcode = zxingcpp.create_barcode(qr_text, zxingcpp.BarcodeFormat.QRCode, ecLevel="L")
            qr = Image.frombytes("L", *self.size_and_bytes(barcode.to_image(scale=scale)))
            screen.paste(qr.convert("RGB"), (397, 126))
        screen.save(os.path.join(self.renders, name + ".png"))

    @staticmethod
    def size_and_bytes(image):
        view = memoryview(image)
        return (view.shape[1], view.shape[0]), bytes(view)

    def check(self, expectations):
        return READ.check(self.renders, expectations)

    def run_main(self):
        output = io.StringIO()
        with contextlib.redirect_stdout(output), contextlib.redirect_stderr(output):
            status = READ.main([self.renders])
        return status, output.getvalue()


class ReadQrCodesTest(ReadQrCodesTestCase):
    def test_a_screen_whose_qr_holds_the_expected_text_in_the_expected_version_passes(self):
        self.write_screen("configuration", WIFI)
        self.assertEqual([], self.check({"configuration": (WIFI, 3)}))


    def test_a_qr_holding_another_text_fails_with_the_text_read(self):
        self.write_screen("configuration", "WIFI:T:WPA;S:BuzzOLive-7A3F;P:k7mq2xw9rt4q;;")
        self.assertEqual(["configuration : le QR porte b'WIFI:T:WPA;S:BuzzOLive-7A3F;P:k7mq2xw9rt4q;;', attendu b'WIFI:T:WPA;S:BuzzOLive-7A3F;P:k7mq2xw9rt4p;;'"],
                         self.check({"configuration": (WIFI, 3)}))

    def test_a_qr_in_another_version_fails_with_both_versions(self):
        self.write_screen("configuration", WIFI)
        self.assertEqual(["configuration : QR de version 3, attendu 4"], self.check({"configuration": (WIFI, 4)}))

    def test_a_screen_without_a_qr_where_one_is_expected_fails(self):
        self.write_screen("configuration")
        self.assertEqual(["configuration : aucun QR lu, attendu un"], self.check({"configuration": (WIFI, 3)}))

    def test_a_missing_render_fails_by_name_and_the_other_screens_are_still_read(self):
        self.write_screen("configuration-321-bytes", "WIFI:T:WPA;S:BuzzOLive-7A3F;P:k7mq2xw9rt4q;;")
        problems = self.check({"configuration": (WIFI, 3), "configuration-321-bytes": (WIFI, 3)})
        self.assertEqual(2, len(problems), problems)
        self.assertEqual("configuration : rendu absent", problems[0])
        self.assertTrue(problems[1].startswith("configuration-321-bytes : le QR porte"), problems[1])

    def test_a_screen_expected_without_a_qr_passes_when_none_is_drawn(self):
        self.write_screen("configuration-without-card")
        self.assertEqual([], self.check({"configuration-without-card": None}))

    def test_a_screen_expected_without_a_qr_fails_when_one_is_drawn(self):
        self.write_screen("configuration-without-card", WIFI)
        self.assertEqual(["configuration-without-card : 1 QR lu, attendu aucun"], self.check({"configuration-without-card": None}))


# La table des écrans de configuration de tools/screen-render/main.cpp : une donnée de spec écrite dans le script, jamais relue dans le code qui dessine (US-FW-022 CA-1, CA-2, CA-6, CA-12).
class ConfigurationScreensTest(ReadQrCodesTestCase):
    def test_the_production_qr_is_the_44_byte_wifi_text_of_ca_12_in_version_3(self):
        text, version = READ.CONFIGURATION_SCREENS["configuration"]
        self.assertRegex(text, r"^WIFI:T:WPA;S:BuzzOLive-[0-9A-F]{4};P:[a-z2-9]{12};;$")
        self.assertEqual((44, 3), (len(text.encode("utf-8")), version))

    def test_the_longest_drawable_text_is_321_bytes_in_version_11(self):
        text, version = READ.CONFIGURATION_SCREENS["configuration-321-bytes"]
        self.assertEqual((321, 11), (len(text.encode("utf-8")), version))

    def test_the_screen_without_a_card_carries_no_qr(self):
        self.assertIsNone(READ.CONFIGURATION_SCREENS["configuration-without-card"])

    def test_main_passes_when_every_configuration_screen_reads_as_expected(self):
        for name, expected in READ.CONFIGURATION_SCREENS.items():
            self.write_screen(name, expected[0] if expected else None, scale=4)  # la version 11 en 8 px ne tiendrait pas dans les 480 px
        status, output = self.run_main()
        self.assertEqual(0, status, output)
        self.assertIn("3 écran(s) de configuration relu(s) comme attendu", output)

    def test_main_fails_and_names_each_problem(self):
        self.write_screen("configuration", WIFI)
        status, output = self.run_main()
        self.assertEqual(1, status)
        self.assertIn("configuration-321-bytes : rendu absent", output)
        self.assertIn("configuration-without-card : rendu absent", output)

if __name__ == "__main__":
    unittest.main()
