#!/usr/bin/env python3
"""Vérifie les tables de partitions : celle du Basic (4 Mo) et celle de l'Advance (16 Mo, décision #255).

Usage : python3 scripts/test_partition_tables.py   (aucune dépendance)
"""
import os
import re
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MIB = 1024 * 1024
APP_ALIGNMENT = 0x10000
DATA_ALIGNMENT = 0x1000


def read_table(name):
    partitions = {}
    with open(os.path.join(ROOT, name), encoding="utf-8") as f:
        for line in f:
            line = line.strip()
            if not line or line.startswith("#"):
                continue
            label, kind, subtype, offset, size = [c.strip() for c in line.split(",")[:5]]
            partitions[label] = {"type": kind, "subtype": subtype, "offset": int(offset, 16), "size": int(size, 16)}
    return partitions


def read(name):
    with open(os.path.join(ROOT, name), encoding="utf-8") as f:
        return f.read()


def check_layout(test, partitions, flash_size):
    ordered = sorted(partitions.items(), key=lambda p: p[1]["offset"])
    for label, p in ordered:
        alignment = APP_ALIGNMENT if p["type"] == "app" else DATA_ALIGNMENT
        test.assertEqual(p["offset"] % alignment, 0, f"{label} mal alignée")
        test.assertLessEqual(p["offset"] + p["size"], flash_size, f"{label} dépasse la flash")
    for (a_label, a), (b_label, b) in zip(ordered, ordered[1:]):
        test.assertLessEqual(a["offset"] + a["size"], b["offset"], f"{a_label} chevauche {b_label}")


class AdvanceTable(unittest.TestCase):
    TABLE = "partitions-advance.csv"

    def setUp(self):
        self.partitions = read_table(self.TABLE)

    def test_the_layout_fits_in_16_mib_without_overlap(self):
        check_layout(self, self.partitions, 16 * MIB)

    def test_nvs_stays_where_the_basic_has_it_so_the_configuration_survives(self):
        basic = read_table("partitions-no-ota.csv")["nvs"]
        self.assertEqual(self.partitions["nvs"], basic)

    def test_the_application_has_4_mib(self):
        self.assertEqual(self.partitions["factory"]["size"], 4 * MIB)
        self.assertEqual(self.partitions["factory"]["type"], "app")

    def test_the_sound_partition_has_4_mib_and_the_label_the_code_mounts(self):
        label = re.search(r'PartitionLabel = "([^"]+)"', read("src/LittleFsSoundFiles.cpp")).group(1)
        self.assertEqual(self.partitions[label]["size"], 4 * MIB)
        self.assertEqual(self.partitions[label]["subtype"], "spiffs")

    def test_the_advance_project_uses_this_table_and_the_basic_keeps_its_own(self):
        self.assertIn(f"board_build.partitions = ../../{self.TABLE}", read("boards/advance/platformio.ini"))
        self.assertIn("board_build.partitions = partitions-no-ota.csv", read("platformio.ini"))


class AdvanceInstallation(unittest.TestCase):
    """La commande de la notice écrit chaque fichier à sa place et ne touche pas à la `nvs` d'un buzzer déjà appairé (US-FW-022 CA-17)."""

    def setUp(self):
        self.partitions = read_table("partitions-advance.csv")
        command = re.search(r"^.*write-flash (.+)$", read("docs/INSTALLATION-BUZZER.md"), re.MULTILINE).group(1).split()
        self.offsets = {name: int(offset, 16) for offset, name in zip(command[::2], command[1::2])}

    def test_each_file_goes_where_the_card_reads_it(self):
        self.assertEqual(self.offsets, {
            "bootloader.bin": 0x0,
            "partitions.bin": 0x8000,
            "firmware.bin": self.partitions["factory"]["offset"],
            "littlefs.bin": self.partitions["spiffs"]["offset"],
        })

    def test_the_configuration_of_a_paired_buzzer_is_not_written(self):
        nvs = self.partitions["nvs"]
        # Les deux premiers fichiers n'ont pas de partition : la table tient dans un secteur, juste avant la `nvs`.
        self.assertEqual(self.offsets["partitions.bin"] + DATA_ALIGNMENT, nvs["offset"])
        for name in ("firmware.bin", "littlefs.bin"):
            self.assertGreaterEqual(self.offsets[name], nvs["offset"] + nvs["size"], name)


class BasicTable(unittest.TestCase):
    def test_the_layout_fits_in_4_mib_without_overlap(self):
        check_layout(self, read_table("partitions-no-ota.csv"), 4 * MIB)


if __name__ == "__main__":
    unittest.main()
