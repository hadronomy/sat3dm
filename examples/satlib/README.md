# SATLIB uf20-91

These five formulas are the first files of the
[uf20-91 set](https://www.cs.ubc.ca/~hoos/SATLIB/Benchmarks/SAT/RND3SAT/uf20-91.tar.gz)
of [SATLIB](https://www.cs.ubc.ca/~hoos/SATLIB/benchm.html), unchanged.
Each one is a random 3SAT formula with 20 variables and 91 clauses, and
each one is satisfiable. The set has 1000 formulas, and sat3dm solves
all of them with its default limits.

Each file ends with a line that holds only `%`, then a line that holds
only `0`. The parser stops at the `%` line.

```sh
sat3dm reduce -in examples/satlib/uf20-01.cnf -solve -show none
```
