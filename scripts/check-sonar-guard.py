#!/usr/bin/env python3
"""Garde Sonar : fige les exclusions admises de sonar-project.properties et interdit NOSONAR (DEBTS.md)."""

import os

ADMITTED_EXCLUSIONS = {
    "sonar.coverage.exclusions": "src/**",
    "sonar.cpd.exclusions": "src/fonts/**",
}


FORBIDDEN_KEY_FRAGMENTS = ("exclusion", "sonar.issue.ignore", "sonar.issue.enforce")


def check_properties(path):
    problems = []
    with open(path, encoding="utf-8") as f:
        for number, line in enumerate(f, start=1):
            if not line.strip() or line.lstrip().startswith(("#", "!")):
                continue
            key, _, value = line.partition("=")
            key, value = key.strip(), value.strip()
            if key in ADMITTED_EXCLUSIONS:
                if value != ADMITTED_EXCLUSIONS[key]:
                    problems.append(f"{path}:{number}: {key} vaut « {value} », seule « {ADMITTED_EXCLUSIONS[key]} » est admise")
            elif any(fragment in key for fragment in FORBIDDEN_KEY_FRAGMENTS):
                problems.append(f"{path}:{number}: exclusion non admise : {key}")
    return problems


def check_nosonar(directories):
    problems = []
    for directory in directories:
        for root, _, names in os.walk(directory):
            for name in sorted(names):
                path = os.path.join(root, name)
                with open(path, encoding="utf-8", errors="replace") as f:
                    for number, line in enumerate(f, start=1):
                        if "nosonar" in line.lower():
                            problems.append(f"{path}:{number}: NOSONAR interdit")
    return problems
