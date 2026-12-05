# Source and comparison provenance

The public artifact is derived only from the AC26 experiment tree supplied with
this repository.  The following mapping is authoritative for benchmark
comparisons.

| Test / released setting | Public test source | Baseline retained in this release | Comparison role |
| --- | --- | --- | --- |
| RL Test / `falcon512` (q=12289,n=512,K=L=1) | `reference/falcon/rl_test.c` | `third_party/falcon512avx2/bench_matvec_falcon_native.c` | native matrix-vector equality baseline |
| RL Test / `falcon1024` (q=12289,n=512,K=L=2) | same Falcon source and binary | same Falcon baseline | flattened 1024-dimensional matrix-vector equality |
| RL Test / `kyber512` (q=3329,n=256,K=5,L=9) | `reference/kyber/rl_test.c`, driver `main_kyber512.c` | `baseline/kyber/bench_kyber_native_mv.c` | native matrix-vector baseline |
| RL Test / `kyber1024` (q=3329,n=256,K=L=4) | same Kyber source and binary | same Kyber baseline | native matrix-vector baseline at K=L=4 |
| RL Test / `dilithium2` (q=8380417,n=256,K=L=4) | `reference/dilithium/rl_test.c`, driver `main_dilithium.c`, mode 2 | `baseline/dilithium/main_baseline.c`, mode 2 | native row-by-row NTT baseline |
| RL Test / `dilithium5` (q=8380417,n=256,K=8,L=7) | same Dilithium sources, mode 5 | same Dilithium baseline, mode 5 | native row-by-row NTT baseline |
| RP Test / `rpt` | `reference/rpt/rp_test.c` (`RPT_REFERENCE=1`) | same source with `RPT_REFERENCE=0` | original direct `B*z-u` comparison branch |

The experiment labels above are defined by their explicit matrix parameters;
`falcon1024` is not the Falcon-1024 signature parameter set, and `kyber512`
does not use the standard Kyber-512 matrix shape. See the
[README parameter map](README.md#rl-test-parameter-settings-and-source-entry-points)
for binaries and configuration records.

## Test names and source filename changes

Documentation uses the paper's **RL Test** (random linearisation test) and
**RP Test** (random projection test). Historical `RLT`, `rlt`, and `brlt`
labels all refer to the RL Test; `RPT` and `rpt` refer to the RP Test.
To make the source names match the paper, the following files were renamed:

| Earlier artifact path | Current artifact path |
| --- | --- |
| `reference/falcon/main.c` | `reference/falcon/rl_test.c` |
| `reference/kyber/brlt_core.c`, `brlt_core.h` | `reference/kyber/rl_test.c`, `rl_test.h` |
| `reference/dilithium/brlt_core.c`, `brlt_core.h` | `reference/dilithium/rl_test.c`, `rl_test.h` |
| `reference/rpt/rpt_verify.c` | `reference/rpt/rp_test.c` |

Falcon's RL Test was already present in `main.c`; it was not missing from the
release. The renames update Makefile paths and header includes without changing
verification logic. Historical internal `brlt_*` / `rlt_*` identifiers, assembly
symbols, the `RPT_REFERENCE` macro, binary names, fixture names, and CLI scheme
labels are retained.

## Implementation and fixture provenance

The public Kyber reference uses the last complete-C verification implementation
from AC26 history (`05dd808`) as the starting point. It restores the final
NTT-domain equality check; the private binary fast path that omitted that check
is deliberately not published. The release includes two small,
parameter-independent x86-64 assembly helpers for vector accumulation, with C
fallbacks selected by `USE_KYBER_ASM=0`. It excludes AC26's private
parameter-specialized assembly kernels, special K=5/L=9 dispatch, packed
binary input path, prefetch policies, and unpublished tuning constants.

The public Falcon and Dilithium reference trees were copied from the original
experiment paths and retain their ordinary C/AVX2 computation paths. Their
baseline sources are not simplified or substituted. The exact third-party
source-package locations and licenses are recorded in `third_party/README.md`.

The historical Dilithium files under the original experiment data directory
must not be used as a single benchmark fixture: their `A`, `z`, `u`, and table
artifacts were produced at different times and are not a coherent input set.
The public `dilithium5-gen` target generates all four files in one run.

The public `data/generator/kyber_gen.c` is derived from
`batch_vrfy_AC26/kyber512_brlt/src/gen_data_kyber512.c`. It retains the native
NTT-domain generation of A, z, u and the matching precomputation table; the
packed binary-output helper and calls are removed, and the usage example uses
a relative public path. It links only the bundled upstream Kyber arithmetic.
`tools/generate_fixtures.py` selects the released generator and matching
filenames for each scheme; it does not change the verification algorithms.

The RP Test branch in `tools/generate_fixtures.py` is a new, self-contained
fixed-seed example generator, not a recovered paper dataset. It constructs
u=B*z and rho=C*B with small integer matrices and 337 projection rows, matching
the algebra and text layout consumed by `reference/rpt/rp_test.c`. Its
distributions and example dimensions are not claimed to reproduce the paper.
RP Test benchmark parsing additionally requires `decision=ACCEPT`; the program's
existing `result=PASS` marker alone denotes successful computation even when
the relation is rejected. The underlying verification logic is unchanged.

The public RP Test implementation retains the original experiment's two
arithmetic paths: the RP Test statistic `u*C_i-z*rho_i` and the direct baseline
`B*z-u`. It replaces only the original verbose file-reading/printing code with
a checked contiguous loader; it does not use sparse, packed, or
parameter-specialized kernels.
