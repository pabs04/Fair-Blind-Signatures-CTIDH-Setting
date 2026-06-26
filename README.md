# FAIR BLIND SIGNATURE SCHEME IN THE CSIDH SETTING

Author: Pablo Cuesta Sánchez\
Academic Year: 2025-2026\
-- Master in Computational and Applied Mathematics --

## Overview

This FBS code is wired to the local hardenedCTIDH implementation in the repository root. Public keys are serialized as the 2047m6l194-bit Montgomery coefficient and private keys use the CSIDH exponent vector from `ctidh.h`. The original implementation can be found at FBS folder. The computed results can be found at build/FBS/results.

## Description of FBS

There are two types of fair blind signatures discussed in the thesis:
- Type I: The judge is able to extract the signed message allowing the signer (or any external party) to link the protocol view to the resulting message-signature pair.
- Type II: The judge may provide additional information to the signer enabling the identification of the user, or equivalently, the recovery of the corresponding protocol view associated with the blind signing interaction.

We particularly emphasize in a configuration with both properties discussed in Type I and II.

There is only one implemented secure FBS scheme described and executable:

- First proposal (7.A): probably inefficient when reaching to secure sizes of parameters, based on CUT-AND-CHOOSE techniques. 
We ellaborate benchmark tests for the following parameters.

## Benchmark Configurations

The following parameter sets are used to evaluate the scalability of the proposed fair blind signature scheme (Scheme 7.A).

| Profile | λ | κ | μ | N | Purpose |
|----------|---|---|---|---|---------|
| Toy | 64 | 8 | 8 | 4 | Functional testing and debugging |
| Small | 128 | 16 | 16 | 8 | Preliminary performance evaluation |
| Medium | 128 | 32 | 32 | 20 | Baseline configuration |
| Large | 128 | 64 | 64 | 40 | Scalability analysis |

where:

- **λ**: security parameter determining the length of the fairness randomness \( \alpha_j \) and \( \beta_j \);
- **κ**: size of the public multikey (polynomial in λ);
- **μ**: number of challenge coordinates per transcript (polynomial in λ);
- **N**: cut-and-choose soundness parameter (the protocol uses \(2N\) commitments and opens \(N\) of them).

## Build and run

Run these commands from the repository root.  They configure and build the FBS user-input benchmark for the enabled CTIDH parameter sets:

```sh
cmake -S . -B build
cmake --build build -j"$(nproc)"
```

The default executable for the 2047m6l194 parameter set is:

```sh
build/FBS/fbs-user-2047m6l194.main
```

Run it without arguments for a small input-preparation smoke test:

```sh
build/FBS/fbs-user-2047m6l194.main
```

The benchmark measures only the material needed by the user: its multikey,
the signer-provided randomized multikey and commitments, and the modeled Judge
fairness values.  Each CSV benchmark run produces one `input_material` row.

### Custom simulation parameters

To run one simulation with parameters chosen from the terminal, use:

```sh
build/FBS/fbs-user-2047m6l194.main -run lambda kappa mu 2N N
```

For example, the Toy parameters `(lambda=64, kappa=8, mu=8, N=4)` are:

```sh
build/FBS/fbs-user-2047m6l194.main -run 64 8 8 8 4
```

The Tanuki parameters `(lambda=128, kappa=70, mu=70, N=1)` are:

```sh
build/FBS/fbs-user-2047m6l194.main -run 128 70 70 2 1
```

This custom `-run` path prints one human-readable simulation summary to the
terminal.  Use the `-bench-fbs-one` commands below when CSV output over several
runs is needed.

### CSV benchmarks

Create the results directory once, then redirect benchmark output there:

```sh
mkdir -p build/results
```

Run one profile once:

```sh
build/FBS/fbs-user-2047m6l194.main -bench-fbs-one Toy 1 \
  > build/results/fbs-toy.csv
```

Run one profile several times (for example, ten times):

```sh
build/FBS/fbs-user-2047m6l194.main -bench-fbs-one Small 10 \
  > build/results/fbs-small_r10.csv
```

The available profiles are `Toy`, `Small`, `Medium`, and `Large`.

Run all four profiles at once, once each:

```sh
build/FBS/fbs-user-2047m6l194.main -bench-fbs 1 \
  > build/results/fbs-all_r1.csv
```

Run all four profiles ten times each:

```sh
build/FBS/fbs-user-2047m6l194.main -bench-fbs 10 \
  > build/results/fbs-all_r10.csv
```

All CSV files created by these examples are in `build/results/`.  The `runs`
argument is the number of repetitions for each selected profile.

To choose the number of OpenMP worker threads for a benchmark, prefix its
command with `OMP_NUM_THREADS`, for example:

```sh
OMP_NUM_THREADS=4 build/FBS/fbs-user-2047m6l194.main -bench-fbs-one Toy 1 \
  > build/results/fbs-toy_threads4.csv
```

In order to obtain mean, median and standard deviation of running times, once the "results.csv" is obtained, run

```sh
python3 FBS/analyze_fbs_csv.py build/results/results.csv
```
