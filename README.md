# WhlClq

WhlClq is the shared source and data repository for two papers by Mircea Ghidarcea.

- [*Static Wheels and Step Identification: Optimal Sets and Rigidity in Clique Products*](https://doi.org/10.5281/zenodo.25026839). The paper proves bounds and equality structure for open-neighborhood separation in direct products of cliques. For the seven-prime wheel, exactly 120 fixed binary probes identify an unknown unit step. The DOI points to the earlier combined preprint.
- [*Step Identification for the Eight-Prime Wheel*](https://doi.org/10.5281/zenodo.25050626). The companion note proves the interval 168–178 and obtains the exact separating number 62 on a related five-factor product. The DOI identifies the first deposited version of the companion.

The papers state the proofs and explain where the finite checks enter. The data and programs below verify the constructions and the completed finite exclusions.

## Run the checks

Use Python 3.10 or later, a C11 compiler and a C++20 compiler. The checks use the Python and C/C++ standard libraries. On Windows, run from a Visual Studio Developer PowerShell for an x64 target, or put compatible C and C++ compilers on PATH. On Linux and macOS, make the system compiler available as cc and c++. The options --cc and --cxx select specific executables.

    python reproduce.py

The program verifies the input hashes and writes a new directory under reproduction_runs. It checks all inputs in series and writes result.json only after the requested checks succeed. The option --tables-only runs the construction and shape checks in Python. Use --out with a new directory to keep the reports elsewhere.

To compare data with a PDF, install Poppler's pdftotext on PATH or make PyMuPDF available to Python. Choose the option for the PDF you have.

    python check_pdf_tables.py --paper combined "path/to/combined-preprint.pdf"
    python check_pdf_tables.py --paper ejc "path/to/journal-manuscript.pdf"
    python check_pdf_tables.py --paper w8 "path/to/eight-prime-wheel.pdf"

The combined layout checks the five tables in the earlier manuscript. The journal layout checks the three seed tables. The companion layout checks the two tables giving the W(8) and projection witnesses. Each comparison reads the printed rows in their layout order. To run it as part of the replay, pass `--pdf` and the same `--paper` option to `reproduce.py`. The default PDF layout is `combined`.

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

## Document versions and provenance

`MANIFEST.json` records SHA-256 digests for the supplied files and identifies the PDF editions. The published DOI records and the revised PDFs are listed separately. `local_replay.json` records the complete Windows replay for the earlier combined manuscript 0.2, including its five printed tables. The original C and C++ checker sources, their inputs and that replay receipt are preserved at [commit `65d1ce6`](https://github.com/mirceag70/WhlClq/tree/65d1ce63707a1f0949f65206dff133e355c38ce2).

`editorial_replay.json` records the targeted Windows replay for the E-JC and W(8) PDFs reviewed before the external report. It covers the Python certificates, the quintet classification and the printed tables in both PDFs.

`review_revision_replay.json` identifies the PDFs revised after that report. It records a fresh comparison of all five printed tables, the small-alphabet footprint checks, and the 192-row mixed construction from the tetrahedral extension and Q33. The cited verification code and data are from [WhlClq v2](https://github.com/mirceag70/WhlClq/tree/8c72fee017e33a15d45c3e59939fc57309f4a2df).

## Expanded clique-product family

Run `python verify_varied_seeds.py` from this directory. The script uses the Python standard library. It checks all fifteen partitions of the marked tetrahedral colours, the two additional starting sets, each of the sixty extensions in `data/varied`, and one mixed two-block example.

`expanded_submission_replay.json` identifies the revised paper and the available companion PDF. `editorial_replay.json` and `review_revision_replay.json` record earlier document revisions. The original code and data remain pinned to the WhlClq v2 commit cited in the paper.
