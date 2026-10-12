#!/usr/bin/env python3
"""Generate a complete run.sh fixture set using the released native formats."""
import argparse
import random
import subprocess
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
SCHEMES = ("falcon512", "falcon1024", "kyber512", "kyber1024",
           "dilithium2", "dilithium5", "rpt")


def generate_rpt(out, dimension):
    """Small-integer synthetic relations, not the paper's sampled distribution.

    B is d by d, u=B*z, C is 337 by d, and rho=C*B. Thus both
    B*z-u and C*u-rho*z vanish. All intermediate values remain integers.
    """
    rng = random.Random(2026)
    d = dimension
    b = [[rng.randrange(-2, 3) for _ in range(d)] for _ in range(d)]
    z = [rng.randrange(-3, 4) for _ in range(d)]
    u = [sum(x*y for x, y in zip(row, z)) for row in b]
    c = [[rng.randrange(-1, 2) for _ in range(d)] for _ in range(337)]

    def write_rows(name, rows, header=None):
        with (out/name).open("w", encoding="utf-8", newline="\n") as f:
            if header:
                f.write(header + "\n")
            for row in rows:
                f.write(" ".join(map(str, row)) + "\n")

    write_rows(f"mat_B_{d}.txt", b, f"{d} {d}")
    write_rows(f"vec_zu_{d}.txt", [z, u])
    write_rows(f"mat_C_{d}.txt", c)
    # Stream rho rather than retaining another projection matrix in memory.
    def rho_rows():
        for row in c:
            acc = [0]*d
            for weight, brow in zip(row, b):
                if weight:
                    acc = [x + weight*y for x, y in zip(acc, brow)]
            yield acc
    write_rows(f"mat_ro_{d}.txt", rho_rows())


def run(*args):
    subprocess.run([str(x) for x in args], check=True)


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--scheme", choices=SCHEMES, required=True)
    ap.add_argument("--rows", type=int, required=True)
    ap.add_argument("--out", type=Path, required=True)
    args = ap.parse_args()
    if args.rows <= 0:
        ap.error("--rows must be positive")
    out = args.out.resolve()
    # Refuse to overwrite or mix fixtures from separate generation runs.
    if out.exists() and (not out.is_dir() or any(out.iterdir())):
        ap.error("--out must be a new or empty directory; use a separate data root")
    out.mkdir(parents=True, exist_ok=True)
    n, scheme = args.rows, args.scheme
    if scheme == "rpt":
        generate_rpt(out, n)
    elif scheme.startswith("falcon"):
        if scheme == "falcon512":
            a, ac, z, u, table = (f"Antt_{n}.txt", f"Acoeff_{n}.txt",
                                 f"z_{n}.txt", f"u_{n}.txt", f"table_{n}.txt")
        else:
            a, ac, z, u, table = (f"Antt_2_2_{n}.txt", f"mat_A_coeff_2_2_{n}.txt",
                                 f"z_2_2_{n}.txt", f"u_2_2_{n}.txt",
                                 f"table_2_2_1024_{n}.txt")
        generator = ROOT / "tools/generate_dataset.py"
        run("python3", generator, "gen-azu", "--scheme", scheme, "--nrows", n,
            "--seed", 12345, "--out", out, "--file-a-coeff", ac,
            "--file-a-ntt", a, "--file-z", z, "--file-u", u)
        run("python3", generator, "gen-table", "--scheme", scheme,
            "--mat-a-ntt", out/a, "--table", out/table,
            "--rows-add", 22, "--table-t", 128, "--seed", 2026)
    elif scheme.startswith("kyber"):
        run("make", "-C", ROOT, "build/kyber-gen")
        k, l, suffix = (5, 9, f"5_9_{n}") if scheme == "kyber512" else (4, 4, f"4_{n}")
        run(ROOT/"build/kyber-gen", out, n, 19, 256, k, l, 2026, suffix)
    else:
        run("make", "-C", ROOT, f"build/{scheme}-gen")
        run(ROOT/f"build/{scheme}-gen", n, 19, 256, out)
    print(f"Ready: --scheme {scheme} --rows {n} --data-root {out}")
    print("Synthetic fixed-seed relation fixtures; not production keys or paper timings.")


if __name__ == "__main__":
    main()
