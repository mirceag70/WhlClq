# WhlClq

WhlClq contains the verification programs and numerical tables for Mircea Ghidarcea’s *Static Wheels and Step Identification: Optimal Sets and Rigidity in Clique Products*, manuscript version 0.2. It reproduces the finite checks behind the seed constructions and the exclusions used in the W(8) bounds. The manuscript gives the proofs and describes how the finite checks enter them.

The fixed, noiseless observation model gives exactly 120 positions for W(7) and a certified interval of 168–178 for W(8). The five-factor projection used in the W(8) argument has separating number 62.

## Run the checks

Use Python 3.10 or later, a C11 compiler and a C++20 compiler. The checks use the Python and C/C++ standard libraries. On Windows, run from a Visual Studio Developer PowerShell for an x64 target, or put compatible C and C++ compilers on PATH. On Linux and macOS, make the system compiler available as cc and c++. The options --cc and --cxx select specific executables.

    python reproduce.py

The program verifies the input hashes and writes a new directory under reproduction_runs. It checks all inputs in series and writes result.json only after the requested checks succeed. The option --tables-only runs the construction checks in Python. Use --out with a new directory to keep the reports elsewhere.

To compare the data with the published PDF itself, install Poppler's pdftotext on PATH or make PyMuPDF available to Python. Pass the PDF as follows.

    python reproduce.py --pdf "path/to/article.pdf"

The separate command below performs only the comparison of the five printed tables. It reads the final PDF layout, including the vertical reading order of the three blocks in Tables 8 and 9.

    python check_pdf_tables.py "path/to/article.pdf"

## Data and verification domains

| Result | Data and test |
|---|---|
| W(7) and the finite seed chain | q16.csv, q17_to_q20.csv and q21_to_q50.csv transcribe Tables 3–5. The final coordinate is the class label. The verifier checks all full and partial signatures and the disjoint blind sets. t16.csv represents the tetrahedral orbit, and w7_crt_positions.csv contains the 120 CRT probes for the printed seed. Both 60-row constructions give 92,160 distinct nonempty CRT signatures. |
| A.1 and A.2 | native/terminality contains the original C kernels. The replay derives blind sets from the printed rows. It checks the seven counts of quartet extensions, the four possibilities for the enlarged triple and the empty-target control. These checks concern extensions of the printed Q50. |
| D.1 | native/three_marks contains the original two catalogue and verification routes. CompleteCatalogue writes the 1,336-key catalogue. VerifiedExtensions independently generates the models and compares full keys, counts and four-clique exclusions. |
| D.2 with two C doubles | native/two_doubles contains the owner catalogue, independent key audit and the two extension algorithms. DoubleOwners writes the 139-key catalogue checked by the other programs. |
| D.2 with one C double | native/one_double contains the normalization audit, clique-cover search and vertex-colouring search. Each search completes all 6,168,960 normalized families. The symbolic normalization and the logical conflict criteria are shared. |
| W(8) and the five-factor projection | w8.csv and projection62.csv transcribe Tables 8 and 9. There are 829,440 and 207,360 signatures respectively. Separate C++ checks run the literal tests and the W(8) arithmetic test on 1,658,880 unit steps. |

Expected counters are in data/expected_native.json. The open problem for W(8) asks whether an 84-row separator exists. The replay tests the finite claims of the paper rather than searching for such a separator.

MANIFEST.json records the SHA-256 of the companion PDF and every supplied file. The file local_replay.json records a complete Windows replay of the verifications, including the comparison of the five printed tables.
