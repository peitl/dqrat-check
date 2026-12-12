# DQRAT-check

DQRAT-check is a checker for proofs in the DQRAT+$`\mathcal{D}^{\forall \text{pure}}`$ format, which builds on the DQRAT format and extends it with a powerful new dependency scheme.
A paper for DQRAT-check is currently under submission to SAT 2026.
At the moment, these instructions are intended for reviewers inspecting the supplementary material.
They will be extended upon publication.

## Install

```bash
git clone https://github.com/peitl/dqrat-check
cmake -Bbuild
cmake --build build
```

optionally followed by `cmake --install build` (will put `dqrat-check` on path, may require `sudo` or modifying [CMAKE_INSTALL_PREFIX](https://cmake.org/cmake/help/latest/variable/CMAKE_INSTALL_PREFIX.html)).
The compiled `dqrat-check` binary is at `build/src/dqrat-check`.

## Usage

`dqrat-check <formula.dqdimcas> <proof.dqrat>` 

The verdict is the line starting with `s` (`s VERIFIED`, `s FAILED` or `s UNKNOWN`), and the exit code matches it:

| exit code | meaning |
|-----------|---------|
| 0 | `s VERIFIED`: the proof is valid (or the formula is found unsatisfiable while reading it) |
| 1 | `s FAILED`: the proof is invalid; also any error (bad arguments, missing file, parse error) |
| 2 | `s UNKNOWN`: all lemmas are correct, but the proof derives no conflict |
