#!/usr/bin/env python3
"""Garde Sonar : fige les exclusions admises de sonar-project.properties et interdit NOSONAR (DEBTS.md)."""


def check_properties(path):
    problems = []
    with open(path, encoding="utf-8") as f:
        for number, line in enumerate(f, start=1):
            key = line.split("=", 1)[0].strip()
            if key == "sonar.exclusions":
                problems.append(f"{path}:{number}: exclusion non admise : {key}")
    return problems
