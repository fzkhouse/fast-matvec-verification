# batch-vrfy-open

Source artifact for the ASIACRYPT 2026 paper on batched verification of
lattice-style matrix-vector relations. This repository contains experimental
research software, not a production cryptographic library.

## Artifact badge scope

This release is submitted for the **Artifacts Available** badge only. It makes
the source code associated with the paper publicly retrievable. It is not a
submission for the Artifacts Functional or Artifacts Reproduced badges, and it
does not claim that a reviewer can reproduce every paper result from this
source archive alone.

Large experiment fixtures and locally generated benchmark CSV files are not
part of the source release. They are ignored by Git. A complete small
Dilithium-5 `.txt` fixture set is shipped in `data/examples/dilithium5/`;
see [the example data-root guide](data/examples/README.md). Every benchmark
command takes an explicit `--data-root` pointing to its matching fixture set.

## Contents and paper correspondence

- `reference/` contains the released RLT and RPT reference implementations.
- `baseline/` contains experiment-specific direct verification baselines.
- `third_party/` contains the upstream Falcon, Kyber, and Dilithium components
  linked by the experiment programs.
- `bench/` and `run.sh` contain benchmark orchestration and CSV summarization.
- `configs/paper.toml` records the grid associated with Table 4 of the paper;
  its dimension sweep also records the 1024-dimensional settings associated
  with Table 2.
- `tests/` contains the release smoke test.

The detailed mapping from released sources to the original experiment tree is
in `PROVENANCE.md`. `OPTIMIZATION_POLICY.md` describes which optimizations are
included in the public reference implementation.

## Platform and dependencies

The paper experiments were developed and run on the following platform:

- CPU: Intel Xeon Platinum 8163 at 2.50 GHz;
- memory: 64 GB;
- operating system: Ubuntu 18.04 LTS, x86-64;
- compiler: GCC 7.3;
- build tool: GNU Make;
- scripts: Bash and Python 3.

The released build requires Linux on x86-64. AVX2 is required by all published
experiment binaries. The Kyber targets additionally require FMA, BMI2, POPCNT,
and AES-NI CPU support. A C11 compiler, GNU Make, Bash, Python 3, the standard C
library, and `libm` are required. The source release was also clean-built and
smoke-tested with GCC 13.3, GNU Make 4.3, and Python 3.12 on Ubuntu 24.04.

## Build and smoke test

```sh
make
make test
```

A successful smoke test ends with:

```text
published binaries and Dilithium-2/-5 fixtures passed
```

The smoke test is included as a basic integrity check for the source release;
it is not a reproduction of the paper's complete experiments.

## Unix line endings (including Windows downloads)

All released text files, including source, shell scripts, and example `.txt`
inputs, use LF (`\n`), not CRLF (`\r\n`). `.gitattributes` enforces LF for text
checkouts even when a Windows Git installation has `core.autocrlf=true`.
`.editorconfig` requests LF from compatible editors. A GitHub source ZIP
contains repository blobs; a Windows Git checkout or editor can otherwise
convert line endings, so inspect the exact checkout/archive being submitted.

```sh
python3 tools/check_line_endings.py                 # working tree / source archive
python3 tools/check_line_endings.py --revision HEAD # committed Git blobs
```

The second command checks the current commit, so uncommitted fixes are not
included. A successful check prints `PASS` and the number of text files checked.
Binary files such as the probability-analysis PDF are excluded. If an existing
Windows checkout predates `.gitattributes`, make a fresh clone after the updated
release is committed, or explicitly save affected text as LF before packaging.

## Run the included example

From the repository root:

```sh
./run.sh --scheme dilithium5 --impl both --rows 8 --runs 1 \
  --data-root ./data/examples/dilithium5 --out results/example-dilithium5.csv
```

This builds the binaries and verifies both implementations using the four
shipped `.txt` files. The CSV should contain one reference row and one baseline
row, both with `pass_count=1`. These synthetic eight-row inputs demonstrate
usage; their timings are not the paper's experimental results.

`--data-root` is a directory containing the input files directly, not the
repository root, `data/`, or a path to one `.txt` file. Relative paths are
resolved from your current working directory; absolute paths also work.
See [data/examples/README.md](data/examples/README.md) for the file headers,
directory tree, and commands to generate another complete dataset.

## Generate and run Falcon, Kyber, or Dilithium fixtures

The released sources can generate complete, matching text datasets for all six
RLT settings without the original private experiment directory:
`falcon512`, `falcon1024`, `kyber512`, `kyber1024`, `dilithium2`, `dilithium5`.
For example:

```sh
python3 tools/generate_fixtures.py --scheme kyber512 --rows 8 \
  --out data/generated/kyber512-example
./run.sh --scheme kyber512 --impl both --rows 8 --runs 1 \
  --data-root data/generated/kyber512-example --out results/kyber512-example.csv
```

Replace `kyber512` with any setting above in BOTH commands and use a separate
output directory. `--out` must be new or empty to avoid mixing unrelated files.
For larger inputs, change `--rows` in both commands. The generators use fixed
seeds for synthetic matrix-vector relations, not signatures, KEM test vectors,
or production keys. Running them does not reproduce the paper's timing tables.
The pure-Python Falcon generator uses schoolbook polynomial multiplication;
large Falcon datasets can take substantial time to generate.

The wrapper selects the native formats and filenames expected by `run.sh`:
Falcon uses the existing NTT/Montgomery Python generator (R=22, T=128), Kyber
uses `build/kyber-gen` (R=19, T=256), and Dilithium uses its mode-specific C
generator (R=19, T=256). The paper's `kyber512` label uses K=5, L=9 here;
`kyber1024` uses K=L=4. Falcon's flattened 1024-dimensional setting uses
n=512, K=L=2, as documented in `configs/falcon1024.toml`.
`make test` generates small fixtures and runs both implementations for all six
settings, in addition to checking the shipped example and LF text format.

## Generate and run an RPT example

RPT can also generate a complete fixture set independently:

```sh
python3 tools/generate_fixtures.py --scheme rpt --rows 8 \
  --out data/generated/rpt-example
./run.sh --scheme rpt --impl both --rows 8 --runs 1 \
  --data-root data/generated/rpt-example --out results/rpt-example.csv
```

For RPT, the shared `--rows` option selects vector dimension d, not the number
of batched polynomial relations. A shipped copy is also available at
`data/examples/rpt/`. The generator constructs dense, small-integer B (d by d),
z, u=B*z, C (337 by d), and rho=C*B. Both verification paths must report
`decision=ACCEPT`. The four filenames are `mat_B_d.txt`, `vec_zu_d.txt`,
`mat_C_d.txt`, and `mat_ro_d.txt`. B starts with `rows cols`; z/u are two vector
lines; C/rho contain matrix rows without headers.

These fixed-seed, exact-relation examples test the released arithmetic and I/O;
they do not reproduce the paper's sampling distributions, probability claims,
or timing tables. The pure-Python dense construction of rho costs O(337*d*d),
so large dimensions can take substantial generation time and storage.
`make test` checks valid-input acceptance, modified-input rejection, and that
the benchmark does not count a rejected RPT fixture as successful.

## Running with external fixtures

The unified command has the following form:

```sh
./run.sh --scheme NAME --impl reference|baseline|both \
  --rows LIST --runs 9 --data-root /path/to/fixtures --out results/output.csv
```

Supported scheme names are listed by:

```sh
./run.sh --help
```

Required filenames inside each `--data-root` directory are:

| Scheme | Required filenames for row count N |
| --- | --- |
| `falcon512` | `Antt_N.txt`, `Acoeff_N.txt`, `z_N.txt`, `u_N.txt`, `table_N.txt` |
| `falcon1024` | `Antt_2_2_N.txt`, `mat_A_coeff_2_2_N.txt`, `z_2_2_N.txt`, `u_2_2_N.txt`, `table_2_2_1024_N.txt` |
| `kyber512` | `mat_A_ntt_5_9_N.txt`, `mat_z_5_9_N.txt`, `mat_u_5_9_N.txt`, `table_5_9_N.txt` |
| `kyber1024` | `mat_A_ntt_4_N.txt`, `mat_z_4_N.txt`, `mat_u_4_N.txt`, `table_4_N.txt` |
| `dilithium2`, `dilithium5` | `mat_A_S.txt`, `mat_z_S.txt`, `mat_u_S.txt`, `table_S.txt`; S is N padded to at least four digits (8 -> `0008`, 10000 -> `10000`) |
| `rpt` | `mat_B_N.txt`, `vec_zu_N.txt`, `mat_C_N.txt`, `mat_ro_N.txt` |

Use coherent files generated for the same scheme, dimensions, and public
matrix. Renaming files from another scheme does not convert their format.
Historical Dilithium files in the original experiment tree are not a matching
set; regenerate them with the released Dilithium generator (see `PROVENANCE.md`).

For example, with separately obtained RPT fixtures:

```sh
./run.sh --scheme rpt --impl both --rows 512,2048,4096,8192 \
  --runs 9 --data-root /path/to/rpt-fixtures
```

The CSV output records the scheme, implementation, dimensions, run count,
successful verification count, and timing summary. File loading and table
decoding occur outside the reported online verification window.

## Auxiliary scripts for numerical evaluation of probability bounds

The `probability_calculation_python/` directory contains auxiliary Python
scripts for numerical evaluations used in the paper:

- `Cw distribution simulation based on Gaussian.py` estimates the distribution
  of $\|C\omega\|$ using empirical Monte Carlo simulations.
- `Abort Probability Analysis Based on Chi-Distribution over Gaussian.py`
  computes the numerical bound $B_2$ for $\mathcal{B}_{\Omega}$.

The directory also contains `norm_distribution_analysis.pdf`, which documents
the associated numerical analysis.

## Security notice

The code is a research benchmark mechanism. It is not an audited,
constant-time implementation and must not replace production Falcon, Kyber,
Dilithium, or other cryptographic libraries.

## Licensing and provenance

Original project code is released under Apache License 2.0; see `LICENSE`.
Third-party source remains under its upstream license. See `NOTICE`,
`third_party/README.md`, and the license file beside each third-party source
tree. `PROVENANCE.md` records the experiment-source mapping.
