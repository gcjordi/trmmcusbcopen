#!/usr/bin/env python3
# -*- coding: utf-8 -*-

"""
Tiny Recursive Model (TRM) minimalista.
- Estat intern (N=8)
- Recursió: s_{t+1} = tanh(Ws*s_t + Wi*x_t + b)
- Sortida: y_t = Wo*s_{t+1}
Entrades:
- Comanda humana (número via teclat): u
- Oscil·lador intern: sin(t)
x_t = [u, sin(t), 1.0]  (3 features)
"""

from __future__ import annotations
import math
import time
import sys
from dataclasses import dataclass
from typing import List, Optional

def clamp(x: float, lo: float, hi: float) -> float:
    return lo if x < lo else hi if x > hi else x

def tanh(x: float) -> float:
    # math.tanh és OK. Clamps per estabilitat.
    return math.tanh(clamp(x, -8.0, 8.0))

def dot(a: List[float], b: List[float]) -> float:
    return sum(x*y for x, y in zip(a, b))

def matvec(M: List[List[float]], v: List[float]) -> List[float]:
    return [dot(row, v) for row in M]

@dataclass
class TRM:
    n_state: int = 8
    n_in: int = 3  # [u, sin(t), 1.0]
    state: Optional[List[float]] = None

    # Pesos “tiny”: hardcoded (pots aprendre'ls després, però aquí ja funciona).
    Ws: List[List[float]] = None
    Wi: List[List[float]] = None
    b:  List[float] = None
    Wo: List[float] = None  # vector de sortida (1 neurona)

    def __post_init__(self):
        if self.state is None:
            self.state = [0.0] * self.n_state

        # Inicialització manual petita, estable
        self.Ws = [
            [0.55, 0.05, 0.00, 0.00, 0.10, 0.00, 0.00, 0.00],
            [0.00, 0.50, 0.08, 0.00, 0.00, 0.10, 0.00, 0.00],
            [0.00, 0.00, 0.52, 0.07, 0.00, 0.00, 0.10, 0.00],
            [0.10, 0.00, 0.00, 0.48, 0.07, 0.00, 0.00, 0.10],
            [0.00, 0.10, 0.00, 0.00, 0.50, 0.07, 0.00, 0.00],
            [0.00, 0.00, 0.10, 0.00, 0.00, 0.50, 0.07, 0.00],
            [0.00, 0.00, 0.00, 0.10, 0.00, 0.00, 0.52, 0.07],
            [0.07, 0.00, 0.00, 0.00, 0.10, 0.00, 0.00, 0.50],
        ]

        self.Wi = [
            [ 0.60, 0.20, 0.00],
            [-0.30, 0.25, 0.10],
            [ 0.15,-0.35, 0.05],
            [ 0.10, 0.10, 0.00],
            [-0.20, 0.15, 0.05],
            [ 0.05, 0.30, 0.00],
            [ 0.25,-0.10, 0.05],
            [-0.10, 0.05, 0.10],
        ]

        self.b  = [0.00, 0.02, -0.01, 0.00, 0.01, 0.00, -0.02, 0.01]
        self.Wo = [0.30, -0.10, 0.25, 0.05, -0.20, 0.15, 0.10, 0.05]

    def step(self, x: List[float]) -> float:
        # s_{t+1} = tanh(Ws*s_t + Wi*x + b)
        a = matvec(self.Ws, self.state)
        ix = matvec(self.Wi, x)
        new_state = [tanh(a[i] + ix[i] + self.b[i]) for i in range(self.n_state)]
        self.state = new_state

        # y = Wo·s
        y = dot(self.Wo, self.state)
        return y

def parse_user_value(line: str) -> Optional[float]:
    line = line.strip()
    if not line:
        return None
    if line.lower() in {"q", "quit", "exit"}:
        raise SystemExit(0)
    try:
        return float(line)
    except ValueError:
        return None

def main():
    trm = TRM()
    dt = 0.15
    t0 = time.time()
    u = 0.0

    print("TRM en execució.")
    print("Entra un número per 'u' (ex: 0.5 o -1). 'q' per sortir.")
    print("Cada tick: u, sin(t), y, estat resum.\n")

    while True:
        # Input no-bloquejant simple (si hi ha stdin interactiu)
        if sys.stdin.isatty():
            try:
                # Mostrem prompt curt; l'usuari pot prémer Enter per mantenir u
                line = input("u> ").strip()
                val = parse_user_value(line)
                if val is not None:
                    u = clamp(val, -2.0, 2.0)
            except (EOFError, KeyboardInterrupt):
                break

        t = time.time() - t0
        x = [u, math.sin(t), 1.0]
        y = trm.step(x)

        # Decisió simple (exemple): 3 nivells
        if y > 0.35:
            decision = "ACTIVAR"
        elif y < -0.35:
            decision = "BLOQUEJAR"
        else:
            decision = "OBSERVAR"

        s = trm.state
        s_summary = f"[{s[0]:+.2f},{s[1]:+.2f},{s[2]:+.2f},...,{s[-1]:+.2f}]"
        print(f"u={u:+.2f}  sin={math.sin(t):+.2f}  y={y:+.3f}  -> {decision}  state={s_summary}")

        time.sleep(dt)

if __name__ == "__main__":
    main()
