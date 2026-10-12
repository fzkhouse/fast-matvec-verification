#!/usr/bin/env python3
"""Check Git-managed text (and nonignored new files) for CRLF or bare CR.

Use --revision HEAD to inspect committed blobs rather than a local checkout.
PDF and NUL-containing files are binary and are not subject to this check.
"""
import argparse
import subprocess
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


def git(*args):
    return subprocess.check_output(["git", "-C", str(ROOT), *args])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--revision", help="Git revision whose blobs to inspect")
    args = parser.parse_args()
    if args.revision:
        # Resolve once to a commit to avoid interpreting revision text as options.
        revision = git("rev-parse", "--verify", "--end-of-options",
                       args.revision + "^{commit}").decode().strip()
        names = git("ls-tree", "-r", "--name-only", "-z", revision).split(b"\0")
    elif (ROOT / ".git").exists():
        names = git("ls-files", "-z", "--cached", "--others",
                    "--exclude-standard").split(b"\0")
    else:
        # A source ZIP/tar has no Git metadata. Skip generated output trees.
        names = [str(p.relative_to(ROOT)).encode("utf-8")
                 for p in ROOT.rglob("*") if p.is_file()
                 and not any(x in {".git", "build", "results", "__pycache__"}
                             for x in p.relative_to(ROOT).parts)
                 and p.relative_to(ROOT).parts[:2] != ("data", "generated")]
    failures, checked = [], 0
    for raw in sorted(set(names) - {b""}):
        name = raw.decode("utf-8")
        if name.lower().endswith(".pdf"):
            continue
        path = ROOT / name
        if args.revision:
            data = git("cat-file", "blob", revision + ":" + name)
        else:
            if path.is_symlink() or not path.is_file():
                continue
            data = path.read_bytes()
        if b"\0" in data:
            continue
        checked += 1
        crlf = data.count(b"\r\n")
        bare = data.count(b"\r") - crlf
        if crlf or bare:
            failures.append(f"{name}: CRLF={crlf}, bare CR={bare}")
    if failures:
        print("FAIL: non-LF line endings\n" + "\n".join(failures))
        return 1
    print(f"PASS: {checked} text files contain no CRLF or bare CR")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
