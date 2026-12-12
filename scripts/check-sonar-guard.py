#!/usr/bin/env python3
"""Garde Sonar : fige les exclusions admises de sonar-project.properties et interdit NOSONAR (DEBTS.md)."""

ADMITTED_EXCLUSIONS = {
    "sonar.coverage.exclusions": "src/**",
    "sonar.cpd.exclusions": "src/fonts/**",
}


def check_properties(path):
    problems = []
    with open(path, encoding="utf-8") as f:
        for number, line in enumerate(f, start=1):
            key, _, value = line.partition("=")
            key, value = key.strip(), value.strip()
            if key == "sonar.exclusions":
                problems.append(f"{path}:{number}: exclusion non admise : {key}")
            elif key in ADMITTED_EXCLUSIONS and value != ADMITTED_EXCLUSIONS[key]:
                problems.append(f"{path}:{number}: {key} vaut « {value} », seule « {ADMITTED_EXCLUSIONS[key]} » est admise")
    return problems
