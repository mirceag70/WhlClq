# WhlClq

WhlClq is the shared source and data repository for two papers by Mircea Ghidarcea.

- *Open-Neighborhood Separation in Direct Products of Cliques*. The paper proves bounds and equality structure for open-neighborhood separation in direct products of cliques. For the seven-prime wheel, exactly 120 fixed binary probes identify an unknown unit step. Its preprint is registered as [*Static Wheels and Step Identification: Optimal Sets and Rigidity in Clique Products*](https://doi.org/10.5281/zenodo.23636467).
- [*Step Identification for the Eight-Prime Wheel*](https://doi.org/10.5281/zenodo.25050625). The technical note proves the interval 168–178 and obtains the exact separating number 62 on a related five-factor product.

The main preprint's concept DOI identifies the collection of versions. The [earlier combined preprint](https://doi.org/10.5281/zenodo.25026839) has its own version DOI, used in the README of the pinned public commit.

The papers state the proofs and explain where the finite checks enter. The data and programs below verify the constructions and the completed finite exclusions.

## Run the checks

Use Python 3.10 or later, a C11 compiler and a C++20 compiler. The checks use the Python and C/C++ standard libraries. On Windows, run from a Visual Studio Developer PowerShell for an x64 target, or put compatible C and C++ compilers on PATH. On Linux and macOS, make the system compiler available as cc and c++. The options --cc and --cxx select specific executables.

    python reproduce.py

The program verifies the input hashes and writes a new directory under reproduction_runs. It checks all inputs in series and writes result.json only after the requested checks succeed. The option --tables-only runs the Python checks, including the adaptive decision tree and the varied-alphabet and balanced seeds. Use --out with a new directory to keep the reports elsewhere.

To compare data with a PDF, install Poppler's pdftotext on PATH or make PyMuPDF available to Python. Choose the option for the PDF you have.

    python check_pdf_tables.py --paper combined "path/to/combined-preprint.pdf"
    python check_pdf_tables.py --paper ejc "path/to/journal-manuscript.pdf"
    python check_pdf_tables.py --paper w8 "path/to/eight-prime-wheel.pdf"

The combined layout checks the five tables in the earlier manuscript. The journal layout checks the three original seed tables and, in the current paper, the 60-row seed for the five-component readout and its two augmentation groups. The note layout checks the two tables giving the W(8) and projection witnesses. To run the comparison as part of the replay, pass `--pdf` and the same `--paper` option to `reproduce.py`. The default PDF layout is `combined`.

## Data and verification domains

| Result | Data and test |
|---|---|
| W(7) and the finite seed chain | `q16.csv`, `q17_to_q20.csv` and `q21_to_q50.csv` give the three seed tables. The final coordinate is the class label. The verifier checks full and partial signatures and disjoint blind sets. `t16.csv` gives the tetrahedral seed, `t17_quartet.csv` its extension and `w7_crt_positions.csv` the 120 CRT probes for the printed seed. Both 60-row constructions give 92,160 distinct nonempty CRT signatures. |
| Terminality of the displayed chain | `native/terminality` contains the C kernels. The replay derives blind sets from the printed rows and checks the seven counts of quartet extensions, the four possibilities for the enlarged triple and the empty-target control. |
| Three-mark exclusion | `native/three_marks` contains the two catalogue and verification routes. `CompleteCatalogue` writes the 1,336-key catalogue. `VerifiedExtensions` independently generates the models and compares full keys, counts and four-clique exclusions. |
| Two internal C doubles | `native/two_doubles` contains the owner catalogue, independent key audit and two extension algorithms. `DoubleOwners` writes the 139-key catalogue checked by the other programs. |
| One internal C double | `native/one_double` contains the normalization audit, clique-cover search and vertex-colouring search. Each search completes all 6,168,960 normalized families. The searches share the symbolic normalization and conflict criteria. |
| W(8) and the five-factor projection | `w8.csv` and `projection62.csv` give the 89-row and 62-row witnesses. There are 829,440 and 207,360 signatures respectively. The C++ checks also verify the W(8) arithmetic lift on 1,658,880 unit steps. |
| W(8) quintet shapes, Appendix F.1 | `python verify_quintet_shapes.py` enumerates 137,904 equality patterns and tests all 240 ABC prefixes per pattern. It compares the complete sets of patterns with the stated types. At footprint size ten, 120 have no complete prefix, split equally between X and Y, and 30 have a complete prefix. Every footprint of size eleven has a complete prefix. |

Expected counters are in `data/expected_native.json`. The existence of an 84-row separator for W(8) remains open. The replay verifies the finite claims stated in the papers.

## Exact adaptive result for W(7)

The explicit decision tree and its generator were supplied with the
independent review of the main manuscript. Run the separate verifier
using Python's standard library.

    python verify_adaptive_w7.py

The tree has 92,160 leaves. The verifier splits the possible steps at
every node using the gcd criterion modulo 510510 and compares those
answers with the clique-product test. All steps reach their own labels.
The worst depth is 28, attained by 50 steps.

The file `data/adaptive/tree28.txt` lists one signed integer per
preorder node. Nonnegative integers index queries in the zero-based
lexicographic order of the one-based alphabets 2, 4, 6, 10, 12, 16.
The zero subtree comes first. A negative integer v encodes the
leaf with label -1 - v. The manifest records the SHA-256
of the LF certificate.

The optional C++20 generator can rebuild the tree with its default seed.

    c++ -O3 -std=c++20 native/adaptive/build_tree.cpp -o build_tree
    ./build_tree > regenerated.txt
    python verify_adaptive_w7.py regenerated.txt

## Tetrahedral exclusion and the 83-row seed

Run the C++20 checks for the W(8) revisions with the C++ compiler on PATH.

    python reproduce.py --w8-followups-only

The same checks are part of the full replay. The runner compares all counters with
`data/expected_w8_followups.json` and compares its generated tetrahedral witness with
`data/w8_a4_witness_roots.csv`.

- The tetrahedral check covers the action in Proposition E.1. Among the 17,280
  labeled tables whose last-coordinate classes are pairwise compatible, the
  minimum fifth-coordinate footprint sum is 276. Global separation requires
  at most 240.
- The literal witness check develops the seven printed roots, using their
  zero-based labels, and tests all 46,080 prefixes for last-coordinate
  compatibility. It also checks the explicit collision in the full product.
- The seed check deletes class 17 from `data/w8.csv` and renumbers class 18.
  It compares scalar and mask signatures at all 783,360 vertices of the
  reduced product. The resulting 83 rows give 783,177 distinct signatures,
  of which 181 occur more than once.

The 83-row diagnostic accepts both LF and CRLF line endings. Keep the
original CSV bytes when running the manifest check.

## Cell weights for the three-mark catalogue

The independent review supplied the rational certificates and a small
counterexample to a universal cell-weight proof. Run the exact checks
with Python's standard library.

    python verify_w8_cell_weights.py
    python verify_w8_cell_weight_example.py

The catalogue check is also part of `reproduce.py --w8-followups-only`
and the full replay. `data/w8_cell_weight_certificates.jsonl` has one
record per core in `data/three_mark_catalogue.csv`. The verifier
regenerates the normalized cores and their extension graphs. It checks
the published keys and counts, the absence of a four-clique, and the
weight inequalities using integers. It requires no linear solver.

Among the 1,336 cores, 24 admit nonnegative cell weights of total
strictly below four that give every candidate footprint weight at
least one. The other 1,312 have a fractional packing of weight at least
four, with total load at most one per cell. These outcomes concern the
ABC footprint candidates of Appendix C.1. Four disjoint extensions
would require an integral packing.

For each record, `B` and `C` list the three quartets in order, with
entries indexed by `A=0,1,2,3`. `den` is the common denominator.
A `cover` pair contains the cell index `60*a+10*b+c` and its numerator.
A `packing` pair contains the candidate index and its numerator.
Candidates are zero-based in lexicographic `B`, then `C` order after
the footprint-disjointness filter. Unlisted weights are zero.

The small example checks the eight printed extensions of catalogue
core 75. Each contributes 24 cells, and no cell belongs to more than two
of them, so admissible cell weights must sum to at least four.

## Document versions and provenance

`MANIFEST.json` records SHA-256 digests for the supplied files and identifies the PDF editions. The published DOI records and the revised PDFs are listed separately. `local_replay.json` records the complete Windows replay for the earlier combined manuscript 0.2, including its five printed tables. The original C and C++ checker sources, their inputs and that replay receipt are preserved at [commit `65d1ce6`](https://github.com/mirceag70/WhlClq/tree/65d1ce63707a1f0949f65206dff133e355c38ce2).

`editorial_replay.json` records the targeted Windows replay for the E-JC and W(8) PDFs reviewed before the external report. It covers the Python certificates, the quintet classification and the printed tables in both PDFs.

`review_revision_replay.json` identifies the PDFs revised after that report. It records a fresh comparison of all five printed tables, the small-alphabet footprint checks, and the 192-row mixed construction from the tetrahedral extension and Q33. The cited verification code and data are from [WhlClq v2](https://github.com/mirceag70/WhlClq/tree/8c72fee017e33a15d45c3e59939fc57309f4a2df).

## Expanded clique-product family

Run `python verify_varied_seeds.py` from this directory. The script uses the Python standard library. It checks all fifteen marked-vertex partitions, all eight opposite-edge coarsenings of the marked-edge seed, the ordered-pair variant, the two additional starting sets, every intermediate set in the six extension chains (119 added classes), and two mixed two-block examples. It also checks the local amalgamation condition at the new endpoints.

The earlier varied seeds and extension chains were published at [commit `c06860a`](https://github.com/mirceag70/WhlClq/commit/c06860ada999cc69f467d9556354667b69eb9716). `data/varied/q20_split_moves.json` pairs the eight original rows with the corresponding rows after splitting the two classes. The marked-edge recipe generates `data/varied/seed_c12_d12_n16.csv`. The new chains are `data/varied/extension_c11_d12.csv` (through last order 40) and `data/varied/extension_c12_d12.csv` (through last order 51). For order 11 on C, identify the marked edges 01 and 23, then compact the remaining C labels in increasing order. Both chains use lexicographic one-based labels for the tetrahedral edges and ordered pairs, with the marked edge labels following the unmarked ones and the ordered-pair E labels following the four vertex labels.

The balanced 36-row seed has a structural compatibility proof in the paper. Run `python verify_balanced_seed.py` to check the reduced column table, all 24 listed quartets, their six-part compatibility graph, the distinguishing-type tests and the signatures of the separating families.

## The H_n profile

Run `python verify_hn.py` to check the four printed orbit representatives
against `data/t64.csv`, verify every prefix from 16 to 64 classes, and
check the two-block example with 128 classes. The fixed-set terminality
check covers both a new quartet and the replacement-triple case. The latter
keeps the existing rows in their original classes and tests the injective
columns subject to the forced first two entries. Earlier terminality
certificates for the independent Q50 branch are preserved above.

The same program constructs the quintets for the exact tail from the
six-cycle decomposition in the paper. It checks the partition of the
2,880 projected points and compares all signatures at 240 classes and for
every last order from 472 to 480. The certificates below order 480 use
the two local quartet replacements described in the paper.
The tests also run under `python reproduce.py --tables-only`.
`hn_profile_replay.json` identifies the PDF and records the checks.

Run `python verify_h70.py` for the orbit replacement. It preserves the
four core triples and two of the five quartet orbits of T64. It adjoins
one orbit of six quartets and three of twelve. The two tables
`data/s65.csv` and `data/s70.csv` have 256 and 276 rows.
The verifier generates their rows from the printed representatives,
checks every full and partial signature from order 65 through 70,
and verifies the two-block endpoint at order 140.
`h70_orbit_replay.json` identifies the corresponding PDF.

## Readouts with one missing or incorrect bit

`data/varied/seed_c8_d8_n16.csv` supplies the 60 base tests. Append the 30 group-2 rows in `data/robust_readouts_augmentations.csv` for the one-erasure schedule, then the 24 group-3 rows for the one-error schedule. The response is 1 exactly when a state differs from the test in every coordinate. The healthy state has the all-ones response. The verifier forms every signature from these rules and compares every unordered pair, including pairs with the healthy state.

The readout CSVs use LF line endings.

On Linux or macOS, compile and run from this directory.

```sh
c++ -O3 -std=c++20 native/readouts/verify_robust_readouts.cpp -o verify_robust_readouts
./verify_robust_readouts data/varied/seed_c8_d8_n16.csv data/robust_readouts_augmentations.csv
```

On Windows, use an x64 Visual Studio Developer PowerShell.

```powershell
cl /EHsc /O2 /std:c++20 /Fe:verify_robust_readouts.exe native/readouts/verify_robust_readouts.cpp
.\verify_robust_readouts.exe data/varied/seed_c8_d8_n16.csv data/robust_readouts_augmentations.csv
```

The expected report is in `data/robust_readouts_verification.json`. The separate program `native/readouts/search_robust_readouts.cpp` records how the two augmentation groups were found. Compile it in the same manner and pass the base CSV and a new output CSV path.

## Earlier PDF checks

`local_replay.json`, `editorial_replay.json`, `review_revision_replay.json` and `expanded_submission_replay.json` record checks of earlier PDF editions. `primary_symbolic_replay.json` identifies the revised main PDF and the checks for the new marked-edge chains and the balanced seed. For a newer PDF, pass its path to `check_pdf_tables.py` with the matching `--paper` option. The tables and verifier sources are tracked directly here.
