# Homework 3 Cache Simulator

Name: Yashika Thapa

## Description

This program simulates a cache using the command line inputs `num_entries`, `associativity`, and an input memory reference file. The cache starts empty. Memory references are treated as word addresses. For the base assignment, each cache block contains one word. The program writes the result to a file named `cache_sim_output`, with one line per memory reference in the format:

```text
ADDR : HIT
```

or

```text
ADDR : MISS
```

## Files

`cache_sim.cpp` contains the C++ source code.

`input_memory_reference_file` is a sample input file.

`cache_sim_output` is the output file produced by the program.

## Build

Compile the program with:

```bash
g++ -std=c++17 -Wall -Wextra -pedantic cache_sim.cpp -o cache_sim
```

## Run

Run the base assignment version with:

```bash
./cache_sim num_entries associativity input_memory_reference_file
```

Example:

```bash
./cache_sim 4 2 input_memory_reference_file
```

## Output

After running the program, the output is written to:

```text
cache_sim_output
```

Each line in the output file contains one memory reference result in this format:

```text
ADDR : HIT
```

or

```text
ADDR : MISS
```

## Extra Credit

This program also supports the extra credit features listed in the assignment.

### Multi word blocks

Run with:

```bash
./cache_sim num_entries associativity input_memory_reference_file block_words
```

### Multi level cache

Run with:

```bash
./cache_sim num_entries associativity input_memory_reference_file block_words l2_num_entries l2_associativity
```

### Miss classification

For extra credit runs, the program can also generate:

```text
cache_sim_extra_credit_output
```

This file includes additional information such as block number, L1 result, L2 result, and miss type.
