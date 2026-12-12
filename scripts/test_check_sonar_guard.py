#!/usr/bin/env python3
"""Vérifie que scripts/check-sonar-guard.py ne laisse passer que les exclusions Sonar admises (DEBTS.md « Garde Sonar »).

Usage : python3 scripts/test_check_sonar_guard.py   (aucune dépendance)
Les tests écrivent des fichiers temporaires : le script prend ses chemins en paramètre.
"""
import contextlib
import importlib.util
import io
import os
import tempfile
import unittest

SCRIPTS = os.path.dirname(os.path.abspath(__file__))


def load_script(file_name):
    spec = importlib.util.spec_from_file_location(file_name.replace("-", "_")[:-3], os.path.join(SCRIPTS, file_name))
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


GUARD = load_script("check-sonar-guard.py")

ALLOWED = "sonar.coverage.exclusions=src/**\nsonar.cpd.exclusions=src/fonts/**\n"


class TempDirTestCase(unittest.TestCase):
    def setUp(self):
        self.dir = tempfile.TemporaryDirectory()
        self.addCleanup(self.dir.cleanup)

    def write(self, name, content):
        path = os.path.join(self.dir.name, name)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", encoding="utf-8") as f:
            f.write(content)
        return path


class PropertiesTest(TempDirTestCase):
    def test_the_two_admitted_exclusions_raise_no_problem(self):
        path = self.write("sonar-project.properties", ALLOWED)
        self.assertEqual([], GUARD.check_properties(path))

    def test_a_sonar_exclusions_key_is_refused_with_file_and_line(self):
        path = self.write("sonar-project.properties", "sonar.sources=lib,src\n" + ALLOWED + "sonar.exclusions=src/fonts/**\n")
        problems = GUARD.check_properties(path)
        self.assertEqual(1, len(problems))
        self.assertTrue(problems[0].startswith(path + ":4:"), problems[0])
        self.assertIn("sonar.exclusions", problems[0])

    def test_an_admitted_key_with_another_value_is_refused(self):
        for line in ["sonar.coverage.exclusions=src/**,lib/**", "sonar.coverage.exclusions=lib/**", "sonar.cpd.exclusions=src/**",
                     "sonar.cpd.exclusions=", "sonar.cpd.exclusions=src/fonts/**,src/GfxScreen.h"]:
            with self.subTest(line=line):
                path = self.write("sonar-project.properties", "sonar.sources=lib,src\n" + line + "\n")
                problems = GUARD.check_properties(path)
                self.assertEqual(1, len(problems), problems)
                self.assertTrue(problems[0].startswith(path + ":2:"), problems[0])

    def test_every_other_exclusion_key_is_refused(self):
        for key in ["sonar.exclusions", "sonar.test.exclusions", "sonar.global.exclusions", "sonar.cpd.cpp.exclusions",
                    "sonar.issue.ignore.multicriteria", "sonar.issue.ignore.block", "sonar.issue.ignore.allfile",
                    "sonar.issue.enforce.multicriteria"]:
            with self.subTest(key=key):
                path = self.write("sonar-project.properties", ALLOWED + key + " = whatever\n")
                problems = GUARD.check_properties(path)
                self.assertEqual(1, len(problems), problems)
                self.assertTrue(problems[0].startswith(path + ":3:"), problems[0])
                self.assertIn(key, problems[0])

    def test_comments_and_blank_lines_are_not_read_as_keys(self):
        content = ("# sonar.exclusions=src/fonts/**\n   # Aucune exclusion des sources\n\n" + ALLOWED
                   + "! sonar.test.exclusions=test/**\n")
        path = self.write("sonar-project.properties", content)
        self.assertEqual([], GUARD.check_properties(path))


class NoSonarTest(TempDirTestCase):
    def test_a_nosonar_comment_is_refused_with_file_and_line(self):
        self.write("src/Clean.h", "int a;\n")
        dirty = self.write("src/Dirty.cpp", "int a;\nint b; // NOSONAR\n")
        problems = GUARD.check_nosonar([os.path.join(self.dir.name, "src")])
        self.assertEqual(1, len(problems))
        self.assertTrue(problems[0].startswith(dirty + ":2:"), problems[0])

    def test_the_case_is_ignored(self):
        for text in ["nosonar", "NoSonar", "//NOSONAR(cpp:S1234)", "/* nosonar */"]:
            with self.subTest(text=text):
                path = self.write("lib/a/b/Case.h", "ok\n" + text + "\n")
                problems = GUARD.check_nosonar([os.path.join(self.dir.name, "lib")])
                self.assertEqual([path + ":2: NOSONAR interdit"], problems)

    def test_every_given_directory_is_scanned_and_the_others_are_not(self):
        in_lib = self.write("lib/L.h", "// NOSONAR\n")
        in_test = self.write("test/T.cpp", "x\n// NOSONAR\n")
        self.write("other/O.h", "// NOSONAR\n")
        roots = [os.path.join(self.dir.name, d) for d in ("lib", "test")]
        problems = GUARD.check_nosonar(roots)
        self.assertEqual([in_lib + ":1: NOSONAR interdit", in_test + ":2: NOSONAR interdit"], problems)


class MainTest(TempDirTestCase):
    def run_main(self, properties, *scanned):
        argv = ["--properties", properties]
        for directory in scanned:
            argv += ["--scan", os.path.join(self.dir.name, directory)]
        err = io.StringIO()
        with contextlib.redirect_stderr(err):
            code = GUARD.main(argv)
        return code, err.getvalue()

    def test_clean_files_exit_zero_without_a_message(self):
        properties = self.write("sonar-project.properties", ALLOWED)
        self.write("src/A.h", "int a;\n")
        self.assertEqual((0, ""), self.run_main(properties, "src"))

    def test_problems_of_both_kinds_exit_one_and_are_all_listed_on_stderr(self):
        properties = self.write("sonar-project.properties", ALLOWED + "sonar.exclusions=lib/**\n")
        dirty = self.write("test/T.cpp", "// nosonar\n")
        code, err = self.run_main(properties, "test")
        self.assertEqual(1, code)
        self.assertEqual([properties + ":3: exclusion non admise : sonar.exclusions", dirty + ":1: NOSONAR interdit"],
                         err.splitlines())


if __name__ == "__main__":
    unittest.main()
