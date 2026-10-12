# Source and comparison provenance

The public artifact is derived only from the AC26 experiment tree supplied with
this repository.  The following mapping is authoritative for benchmark
comparisons.

| Scheme | Public RLT source | Baseline retained in this release | Original benchmark role |
| --- | --- | --- | --- |
| Falcon-512 | `reference/falcon` | `third_party/falcon512avx2/bench_matvec_falcon_native.c` | native matrix-vector equality baseline |
| Kyber-512 (K=5,L=9) | `reference/kyber` | `baseline/kyber/bench_kyber_native_mv.c` | native matrix-vector baseline |
| Dilithium-5 | `reference/dilithium` | `baseline/dilithium/main_baseline.c` | native row-by-row NTT baseline |
| RPT | `reference/rpt/rpt_verify.c` (`RPT_REFERENCE=1`) | same source with `RPT_REFERENCE=0` | original direct `B*z-u` comparison branch |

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

The RPT branch in `tools/generate_fixtures.py` is a new, self-contained
fixed-seed example generator, not a recovered paper dataset. It constructs
u=B*z and rho=C*B with small integer matrices and 337 projection rows, matching
the algebra and text layout consumed by `reference/rpt/rpt_verify.c`. Its
distributions and example dimensions are not claimed to reproduce the paper.
RPT benchmark parsing additionally requires `decision=ACCEPT`; the program's
existing `result=PASS` marker alone denotes successful computation even when
the relation is rejected. The underlying verification logic is unchanged.

The public RPT implementation retains the original experiment's two
arithmetic paths: the RPT statistic `u*C_i-z*rho_i` and the direct baseline
`B*z-u`. It replaces only the original verbose file-reading/printing code with
a checked contiguous loader; it does not use sparse, packed, or
parameter-specialized kernels.
