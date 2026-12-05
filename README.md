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

## Test names used in the paper and artifact

The documentation uses the paper's names, **RL Test** and **RP Test**.
Earlier artifact versions used the following abbreviations for the same tests:

| Paper name | Meaning | Historical artifact names and identifiers | Current source filename |
| --- | --- | --- | --- |
| RL Test | Random linearisation test | `RLT`, `rlt`, `brlt`, `brlt_*` | `rl_test.c` in each of `reference/falcon/`, `reference/kyber/`, and `reference/dilithium/` |
| RP Test | Random projection test | `RPT`, `rpt`, `RPT_REFERENCE` | `reference/rpt/rp_test.c` |

The historical `brlt` prefix identifies the batched RL Test implementation;
it does not denote an additional test. Internal C/assembly identifiers retain
these prefixes for source provenance. Existing command-line scheme names,
binary names, and CSV fields are retained; for example, `--scheme rpt` selects
the RP Test. For every scheme, `--impl reference` selects the corresponding
test, `--impl baseline` selects its direct comparison, and `--impl both` runs
both paths.

## Contents and paper correspondence

| Path | Contents and role |
| --- | --- |
| [reference/](reference/) | RL Test implementations for **Falcon, Kyber, and Dilithium**, plus the RP Test in `reference/rpt/`. Exact sources and parameter settings are listed below. |
| [baseline/](baseline/) | Direct matrix-vector verification baselines for Kyber and Dilithium. The Falcon baseline is in `third_party/falcon512avx2/bench_matvec_falcon_native.c`; the RP Test's direct baseline is a compile-time branch of `reference/rpt/rp_test.c`. |
| [third_party/](third_party/README.md) | Bundled upstream Falcon, Kyber, and Dilithium arithmetic and their licenses, linked by the released programs. |
| [bench/](bench/) | `paper_bench.py` selects binaries and fixture filenames, runs benchmarks, and summarizes timings in CSV; `benchmark.sh` wraps `run.sh` using environment variables. |
| [configs/](configs/) | Six RL Test parameter descriptions and `paper.toml`, which records the Table 4 comparison grid and the Table 2 dimension sweep. These are descriptive records; `run.sh` takes explicit arguments rather than loading TOML files. |
| [data/](data/) | `examples/dilithium5/` and `examples/rpt/` contain shipped small fixtures; `generator/` contains native Kyber/Dilithium C generators. `generator.py` is an auxiliary generic relation generator whose output is not a complete `run.sh` fixture set. See [the data guide](data/examples/README.md). |
| [tools/](tools/) | `generate_fixtures.py` creates complete fixtures for all released settings; `generate_dataset.py` supplies Falcon relation/table generation; `check_line_endings.py` checks text-file LF format. |
| [tests/](tests/) | Release smoke checks for all six RL Test settings, the shipped Dilithium example, RP Test acceptance/rejection, benchmark success accounting, and LF format. |
| [probability_calculation_python/](probability_calculation_python/) | Auxiliary probability-bound scripts and `norm_distribution_analysis.pdf`; described below. |
| [src/](src/) | Auxiliary portable schoolbook relation checker (`verify.c`). It is not built by the released Makefile or used for paper benchmark comparisons; the released test implementations are in `reference/`. |
| [Makefile](Makefile), [run.sh](run.sh) | Build/test targets and the unified benchmark entry point. |
| `build/`, `data/generated/`, `results/` | Generated binaries, local fixtures, and benchmark CSV outputs. These directories are ignored by Git and are not part of the source release. |
| [PROVENANCE.md](PROVENANCE.md), [OPTIMIZATION_POLICY.md](OPTIMIZATION_POLICY.md) | Source history, baseline mapping, filename changes, and the public implementation's optimization policy. |
| [LICENSE](LICENSE), [NOTICE](NOTICE) | Project licensing and third-party notices. `.gitattributes`, `.editorconfig`, and `.gitignore` control text format and generated-file exclusions. |

### RL Test: parameter settings and source entry points

For the polynomial relation `u = A*z`, `q` is the modulus, `n` is the
polynomial degree, and `A` has `K` rows and `L` columns of polynomials.
`--rows` is the number of relations in the batch. Each row below selects the
RL Test with `--impl reference`:

| `--scheme` | q | n | K | L | RL Test source | Binary under `build/` | Parameter record |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `falcon512` | 12289 | 512 | 1 | 1 | [falcon/rl_test.c](reference/falcon/rl_test.c) | `falcon-reference` | [falcon512.toml](configs/falcon512.toml) |
| `falcon1024` | 12289 | 512 | 2 | 2 | [falcon/rl_test.c](reference/falcon/rl_test.c) | `falcon-reference` | [falcon1024.toml](configs/falcon1024.toml) |
| `kyber512` | 3329 | 256 | 5 | 9 | [kyber/rl_test.c](reference/kyber/rl_test.c), driver `main_kyber512.c` | `kyber-reference` | [kyber512.toml](configs/kyber512.toml) |
| `kyber1024` | 3329 | 256 | 4 | 4 | [kyber/rl_test.c](reference/kyber/rl_test.c), driver `main_kyber512.c` | `kyber-reference` | [kyber1024.toml](configs/kyber1024.toml) |
| `dilithium2` | 8380417 | 256 | 4 | 4 | [dilithium/rl_test.c](reference/dilithium/rl_test.c), driver `main_dilithium.c` | `dilithium2-reference` (`DILITHIUM_MODE=2`) | [dilithium2.toml](configs/dilithium2.toml) |
| `dilithium5` | 8380417 | 256 | 8 | 7 | [dilithium/rl_test.c](reference/dilithium/rl_test.c), driver `main_dilithium.c` | `dilithium-reference` (`DILITHIUM_MODE=5`) | [dilithium5.toml](configs/dilithium5.toml) |

These are the artifact's experiment labels and matrix shapes. In particular,
`kyber512` uses the paper's `K=5, L=9` shape, and `falcon1024` denotes the
flattened dimension `K*n = 2*512 = 1024`, not the Falcon-1024 signature
parameter set. Both Falcon settings share one binary, which reads `K` and `L`
from the matching fixture headers; both Kyber settings also share one binary.
The complete-fixture generator uses `R=22, T=128` for Falcon and `R=19, T=256`
for Kyber and Dilithium, where `R` is the table's number of precomputed rows
and `T` is the bucket count.

The Table 4 grid in `configs/paper.toml` lists batch sizes for `falcon512`,
`kyber512`, and `dilithium5`, plus the RP Test dimensions below. Its Table 2
dimension sweep fixes 3000 relations and flattened dimension 1024; the
corresponding released settings are `kyber1024` (q=3329), `falcon1024`
(q=12289), and `dilithium2` (q=8380417).

**Falcon's RL Test is included.** In earlier versions it was in
`reference/falcon/main.c`, with the core function `brlt_common_poly_ws()`
and the batching routine `bucket_poly_lazy()`. That file is now named
`reference/falcon/rl_test.c` to make it discoverable alongside the Kyber and
Dilithium RL Test sources. Its `main()` loads the offline table and invokes
the online test; `ntt.c` and `poly.c` provide supporting arithmetic.

### RP Test: parameters and source entry point

`--scheme rpt --impl reference` runs [reference/rpt/rp_test.c](reference/rpt/rp_test.c),
compiled as `build/rpt-reference` with `RPT_REFERENCE=1`.
The same source compiled with `RPT_REFERENCE=0` produces `build/rpt-baseline`,
which directly computes `B*z-u`. The RP Test computes `C*u-rho*z`, with the
offline matrix `rho=C*B`.

[configs/paper.toml](configs/paper.toml) records vector dimensions
`d = 512, 2048, 4096, 8192` and bound `50`. The released fixture generator uses
`B` of shape `d` by `d` and `C` and `rho` of shape `337` by `d`.
For this test, `--rows` selects `d`, and the benchmark wrapper passes bound
`50`. The shipped example uses `d=8`. These are integer matrix/vector inputs,
separate from the six polynomial RL Test parameter settings above.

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
RL Test settings without the original private experiment directory:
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

## Generate and run an RP Test example

RP Test can also generate a complete fixture set independently:

```sh
python3 tools/generate_fixtures.py --scheme rpt --rows 8 \
  --out data/generated/rpt-example
./run.sh --scheme rpt --impl both --rows 8 --runs 1 \
  --data-root data/generated/rpt-example --out results/rpt-example.csv
```

For RP Test, the shared `--rows` option selects vector dimension d, not the number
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
the benchmark does not count a rejected RP Test fixture as successful.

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

For example, with separately obtained RP Test fixtures:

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
