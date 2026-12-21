# FRV Mapper

FRV Mapper locates each sequence in a FindFRs FRV FASTA file within an original reference FASTA and writes every exact match to BED.

The mapper builds one Aho–Corasick automaton for all FRVs, including their reverse complements, then scans each reference record once. Matching is exact and case-insensitive. IUPAC symbols are matched literally; unsupported characters in a reference sequence reset the automaton so a match cannot span them.

## Build

```bash
cmake -S . -B build
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Run

```bash
./build/frv-mapper <frv.fasta> <reference.fasta> <output.bed>
```

FASTA records may wrap across lines. The BED output has four tab-separated columns:

```text
reference_record  start  end  fr_id:variant_id
```

Coordinates are zero-based and end-exclusive. Matches are emitted in scan order, so their end coordinates are nondecreasing within each reference record. The reference name is the first whitespace-delimited token in the FASTA header. Both orientations are searched; palindromic FRVs are inserted only once.

The fourth column converts FindFRs FASTA identifiers such as `FR12_var3` to `12:3`, matching the identifier format previously used in FindFRs BED output and expected by bed2graph.
