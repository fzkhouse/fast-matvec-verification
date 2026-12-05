# A complete example data root

`dilithium5/` contains four matching, synthetic text fixtures generated together
by the released `build/dilithium5-gen` program. They are included in the source
release, so the following command requires no private dataset or download:

```sh
# From the repository root on Linux x86-64 with AVX2:
./run.sh --scheme dilithium5 --impl both --rows 8 --runs 1 \
  --data-root ./data/examples/dilithium5 --out results/example-dilithium5.csv
```

Both CSV records should have `pass_count=1`. Timings depend on the machine.
These eight-row inputs demonstrate the file format and command interface;
they are not the large datasets or timing results used in the paper. Parameters
are q=8380417, n=256, K=8, L=7, R=19, T=256, matching the existing smoke-test
table settings. The generators use fixed, noncryptographic seeds for fixtures.

```text
data/examples/               # NOT the --data-root for this command
  dilithium5/               # this directory IS the --data-root
    mat_A_0008.txt
    mat_z_0008.txt
    mat_u_0008.txt
    table_0008.txt
```

`--rows 8` selects suffix `0008`; passing another row count requires the
corresponding complete file set. These files cannot be used for another scheme.
All files use decimal integers separated by spaces and LF line endings.

| File | Purpose | First line |
| --- | --- | --- |
| `mat_A_0008.txt` | Coefficient-domain A, K by L polynomials | `8380417 256 8 7` |
| `mat_z_0008.txt` | Eight input rows, L polynomials each | `8380417 256 8 7` |
| `mat_u_0008.txt` | Matching u=A*z, K polynomials per row | `8380417 256 8 8` |
| `table_0008.txt` | Precomputed table associated with the same A | `8380417 256 19 256 8 7` |

Grid headers are `q n rows cols`, followed by `rows*cols` lines of `n`
coefficients. The table uses a different format: `q n R T K L`, followed by
the arrays written by `reference/dilithium/io.c:table_save`. Do not substitute
an unrelated table or combine files from separate experiments.

To regenerate this complete example without overwriting the shipped files:

```sh
make build/dilithium5-gen
mkdir -p data/generated/example-dilithium5
./build/dilithium5-gen 8 19 256 data/generated/example-dilithium5
./run.sh --scheme dilithium5 --impl both --rows 8 --runs 1 \
  --data-root data/generated/example-dilithium5 \
  --out results/regenerated-example.csv
```

For a larger dataset, replace `8` with the desired row count in BOTH generator
and benchmark commands. Generation time and storage grow with the row count.
For Dilithium-2 use `build/dilithium2-gen` and `--scheme dilithium2` with a
separate data root. `data/generator.py` is a generic relation-format utility;
its `A.txt`, `z.txt`, `u.txt` output is not a complete fixture set for `run.sh`.

## RP Test example data root

`rpt/` contains a complete eight-dimensional synthetic RP Test relation:

```sh
./run.sh --scheme rpt --impl both --rows 8 --runs 1 \
  --data-root data/examples/rpt --out results/example-rpt.csv
```

The directory contains `mat_B_8.txt` (header `8 8`, then B's rows),
`vec_zu_8.txt` (z then u, without a header), `mat_C_8.txt` (337 rows, no header),
and `mat_ro_8.txt` (337 rows, no header). Each row/vector has eight integers.
Here u=B*z and rho=C*B, so both paths accept. All four files use LF.
Regenerate in a new directory with:

```sh
python3 tools/generate_fixtures.py --scheme rpt --rows 8 \
  --out data/generated/rpt-example
```

`--rows` means vector dimension for RP Test. These small-integer examples test
arithmetic and file loading, not the paper's input distribution or timings.
