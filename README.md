# PFAPI24_Marina_10797189: industrial bakery simulator

![language](https://img.shields.io/badge/language-C-A8B9CC?style=flat-square&logo=c&logoColor=white)
![Politecnico di Milano](https://img.shields.io/badge/Politecnico%20di%20Milano-Algoritmi%20e%20Strutture%20Dati-lightgrey?style=flat-square)

Discrete-time simulator of the inventory and order management of an industrial bakery, written in C
to run within the time and memory limits of the course.

![Compilation outcome](./compilation_outcome.JPG)

- Course: Algoritmi e Strutture Dati (Algorithms and Data Structures)
- Academic year: 2023/2024
- Language: C
- Final grade: 30/30 cum laude

## Author

- Alessandro Marina (alessandro.marina@mail.polimi.it)

## Implementation status

Legend:

- 🟢: Implemented
- 🟡: Work in progress
- 🔴: Not implemented

Each row is a grade band of the official test suite, defined by a time limit and a memory limit. All
bands are passed, including the honours one.

| Time limit | Memory limit | Grade | Status |
|------------|--------------|-------|--------|
| 14.000 s   | 35.0 MiB     | 18    | 🟢     |
| 11.500 s   | 30.0 MiB     | 21    | 🟢     |
| 9.000 s    | 25.0 MiB     | 24    | 🟢     |
| 6.500 s    | 20.0 MiB     | 27    | 🟢     |
| 4.000 s    | 15.0 MiB     | 30    | 🟢     |
| 1.500 s    | 14.0 MiB     | 30L   | 🟢     |

## Overview

The program reads a stream of commands from standard input and advances a discrete time counter, one
step per command. It keeps track of the ingredients in stock with their expiry dates, of the recipes
of the bakery, and of the pending customer orders, and it writes the outcome of every command to
standard output.

The whole grade of the course depends on staying inside the limits of the table above. Recipes and
ingredients are kept in binary search trees, the batches of each ingredient in an array sorted by
expiry date, and the orders in linked lists.

## How to run

There are two versions of the program, each in a single file:

- `Open.c` is the graded version. It is tuned to the official test suite, with names of up to 19
  characters and input buffers cut to the size those tests need, so it does not run every sample in
  `test/`.
- `General.c` is the same simulator without that tuning. It accepts names and lines of any length and
  passes all the samples in `test/`.

Both need only the C standard library and `getchar_unlocked`, which is POSIX: on Windows, compile them
under WSL.

```shell
gcc -O2 General.c -o bakery
./bakery < test/example.txt
```

The output can be compared with `test/example.output.txt`.

## Repository layout

| Path                      | Content                                      |
| ------------------------- | -------------------------------------------- |
| `Open.c`                  | Graded version, tuned to the official tests  |
| `General.c`               | Same simulator without the tuning            |
| `test/`                   | Sample inputs, each with its expected output |
| `tries/`                  | Notes on buffer sizes and execution times    |
| `PFAPI_23-24_EN.pdf`      | Assignment, in English                       |
| `PFAPI_23-24.pdf`         | Assignment, in Italian                       |
| `compilation_outcome.JPG` | Result on the official test suite            |
