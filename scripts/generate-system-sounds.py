#!/usr/bin/env python3
"""Génère les dix sons système du buzzer en WAV PCM 16 bits mono 16 kHz (US-FW-021 CA-11, décision #144, D3).

Usage : python3 scripts/generate-system-sounds.py [dossier de sortie, par défaut data/]
Aucune dépendance : bibliothèque standard seulement.

Un fichier par `sound_id` du catalogue de US-018 : `<sound_id>.wav`, casse exacte. Le dossier `data/` est ignoré par git ;
le script de smoke grave son contenu dans la partition LittleFS (`pio run -e esp32 -t uploadfs`).
Pour changer un son, on modifie `SOUNDS` ici : le code du buzzer n'est pas touché.

Les sons sont des suites de notes (sinus, carré ou dent de scie) avec une enveloppe qui évite les claquements. La
sortie est déterministe : mêmes notes, mêmes octets (sur une même machine : `math.sin` peut différer d'un bit d'une
plateforme à l'autre). Chaque son dure 1,5 s au plus (budget de 469 Kio pour les dix) et son pic reste sous
`PEAK` : le volume final est une constante du firmware (décision #144, D5).
"""
import math
import os
import struct
import sys
import wave

SAMPLE_RATE = 16000
PEAK = 0.8  # fraction de la pleine échelle : de la marge avant l'amplificateur
MAX_SECONDS = 1.5
FADE_SECONDS = 0.01  # fondu d'entrée et de sortie de chaque note

# Hauteurs (Hz).
C4, E4, G4 = 261.63, 329.63, 392.00
A4 = 440.00
C5, E5, G5, A5 = 523.25, 659.25, 783.99, 880.00
C6 = 1046.50


def sine(phase):
    return math.sin(2 * math.pi * phase)


def square(phase):
    return 1.0 if (phase % 1.0) < 0.5 else -1.0


def saw(phase):
    return 2.0 * (phase % 1.0) - 1.0


def note(frequency, seconds, wave_shape=sine, gain=1.0, end_frequency=None, tremolo_hz=0.0):
    """Les échantillons (flottants de -1 à 1) d'une note ; `end_frequency` fait glisser la hauteur."""
    count = int(round(seconds * SAMPLE_RATE))
    fade = max(1, int(FADE_SECONDS * SAMPLE_RATE))
    samples = []
    phase = 0.0
    for i in range(count):
        progress = i / count
        current = frequency if end_frequency is None else frequency + (end_frequency - frequency) * progress
        phase += current / SAMPLE_RATE
        value = wave_shape(phase) * gain
        if tremolo_hz:
            value *= 0.6 + 0.4 * sine(tremolo_hz * i / SAMPLE_RATE)
        value *= min(1.0, i / fade, (count - 1 - i) / fade)
        samples.append(value)
    return samples


def rest(seconds):
    return [0.0] * int(round(seconds * SAMPLE_RATE))


def sequence(*parts):
    return [sample for part in parts for sample in part]


SOUNDS = {
    # Appui accepté : un « bip » bref et clair.
    "BUZZ_PRESSED": sequence(note(A5, 0.12, sine, 0.9)),
    # Appui retenu par le hub (un autre a buzzé avant) : un « toc » grave.
    "BUZZ_LOCKED": sequence(note(220.0, 0.22, sine, 1.0, end_frequency=150.0)),
    # Appui invalidé : un bourdonnement carré qui retombe.
    "BUZZ_INVALIDATED": sequence(note(180.0, 0.45, square, 0.5, end_frequency=110.0)),
    # Bonne réponse : arpège montant do-mi-sol-do.
    "CORRECT_ANSWER": sequence(
        note(C5, 0.12), note(E5, 0.12), note(G5, 0.12), note(C6, 0.4, sine, 0.9)
    ),
    # Mauvaise réponse : deux notes graves qui descendent.
    "WRONG_ANSWER": sequence(note(G4, 0.25, saw, 0.5), note(C4, 0.5, saw, 0.5)),
    # Fin du temps : trois bips égaux.
    "TIMER_END": sequence(
        note(1000.0, 0.15, sine, 0.9), rest(0.1), note(1000.0, 0.15, sine, 0.9), rest(0.1), note(1000.0, 0.15, sine, 0.9)
    ),
    # Début de partie : fanfare montante.
    "GAME_START": sequence(
        note(C5, 0.15, square, 0.4), note(C5, 0.15, square, 0.4), note(G5, 0.15, square, 0.4), note(C6, 0.6, square, 0.4)
    ),
    # Fin de partie : fanfare conclusive, plus longue.
    "GAME_END": sequence(
        note(G5, 0.2, square, 0.4), note(E5, 0.2, square, 0.4), note(G5, 0.2, square, 0.4),
        note(C5, 0.3, square, 0.4), note(C6, 0.55, sine, 0.9),
    ),
    # Ambiance d'attente : nappe douce qui pulse (coupée par tout autre son).
    "WAITING": sequence(note(A4, 1.5, sine, 0.35, tremolo_hz=3.0)),
    # Suspense : tension montante, trémolo rapide.
    "SUSPENSE": sequence(note(A4, 1.5, saw, 0.3, end_frequency=C5 * 1.5, tremolo_hz=9.0)),
}


def to_pcm(samples):
    """Les octets PCM 16 bits petit-boutien ; 1,0 devient `PEAK` de la pleine échelle (les gains des notes sont <= 1)."""
    scale = PEAK * 32767
    return b"".join(struct.pack("<h", int(round(max(-1.0, min(1.0, s)) * scale))) for s in samples)


def write_wav(path, samples):
    with wave.open(path, "wb") as out:
        out.setnchannels(1)
        out.setsampwidth(2)
        out.setframerate(SAMPLE_RATE)
        out.writeframes(to_pcm(samples))


def generate(out_dir):
    os.makedirs(out_dir, exist_ok=True)
    paths = []
    for sound_id, samples in SOUNDS.items():
        path = os.path.join(out_dir, sound_id + ".wav")
        write_wav(path, samples)
        paths.append(path)
    return paths


def main(argv):
    out_dir = argv[1] if len(argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "data")
    for path in generate(out_dir):
        print(path)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
