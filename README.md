<div align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset=".github/assets/banner-dark.svg" />
    <img src=".github/assets/banner-light.svg" alt="sat3dm: reduce 3SAT to three-dimensional matching" width="100%" />
  </picture>
  <p></p>
  <a href="https://github.com/hadronomy/sat3dm/blob/main/LICENSE">
    <picture>
      <source media="(prefers-color-scheme: dark)" srcset="https://shieldcn.dev/github/license/hadronomy/sat3dm.svg?mode=dark" />
      <img alt="MIT License" src="https://shieldcn.dev/github/license/hadronomy/sat3dm.svg?mode=light" />
    </picture>
  </a>
  <a href="https://github.com/hadronomy/sat3dm/stargazers">
    <picture>
      <source media="(prefers-color-scheme: dark)" srcset="https://shieldcn.dev/github/stars/hadronomy/sat3dm.svg?mode=dark" />
      <img alt="GitHub stars" src="https://shieldcn.dev/github/stars/hadronomy/sat3dm.svg?mode=light" />
    </picture>
  </a>
  <p></p>
  <p align="center">
    <strong>Reduce 3SAT to three-dimensional matching, and solve the result.</strong><br />
    <sub>The construction of Garey and Johnson in C++23, with an exact solver and a check of every answer.</sub>
  </p>
  <p></p>
  <a href="#the-reduction">Reduction</a> •
  <a href="#build">Build</a> •
  <a href="#usage">Usage</a> •
  <a href="#development">Development</a> •
  <a href="#references">References</a>
  <hr />
</div>

`sat3dm` uses the construction of Garey and Johnson to reduce 3SAT to
three-dimensional matching (3DM). It reads a formula in DIMACS CNF, a text
format for SAT formulas. It lists the triples of the 3DM instance by gadget.
A gadget is a group of triples with a specific role. With `-solve`, the program
searches for a matching. If it finds one, it uses the matching to find a truth
assignment that satisfies the formula.

```console
$ sat3dm reduce -in examples/satisfiable.cnf -solve -show none
3SAT: 3 variables, 2 clauses
  c₁  u₁ ∨ ū₂ ∨ u₃
  c₂  ū₁ ∨ u₂ ∨ u₃

3DM: q = 2mn = 12, |M| = 2mn + 3m + 2m²n(n−1) = 12 + 6 + 48 = 66

Matching: 12 triples cover each of the 36 elements exactly once
  u₁ = 1  T₁ᵗ  leaves free u₁[1] u₁[2]
  u₂ = 1  T₂ᵗ  leaves free u₂[1] u₂[2]
  u₃ = 1  T₃ᵗ  leaves free u₃[1] u₃[2]
  c₁  covers u₁[1]
  c₂  covers u₂[2]
  g₁, g₂  cover u₁[2] u₂[1] u₃[1] u₃[2]

satisfiable  u₁ = 1  u₂ = 1  u₃ = 1
```

## The two problems

A 3SAT instance has $`n`$ variables $`u_1, \dots, u_n`$ and $`m`$ clauses
$`c_1, \dots, c_m`$. A literal is a variable $`u_i`$ or its negation
$`\bar{u}_i`$. A clause contains three distinct literals. A clause is true if
at least one of its literals is true. The problem asks whether a truth
assignment makes every clause true.

A 3DM instance has three disjoint sets $`W`$, $`X`$, and $`Y`$, each with
$`q`$ elements. It also has a set of triples
$`M \subseteq W \times X \times Y`$. A matching is a set of $`q`$ triples
from $`M`$ that covers each element of $`W \cup X \cup Y`$ exactly once.
The problem asks whether $`M`$ contains a matching.

3DM is in NP because a matching is a certificate that a program can check in
polynomial time. Karp showed in 1972 that 3DM is NP-complete. Garey and Johnson
prove the same result with the reduction from 3SAT in Theorem 3.2 (1979).

## The reduction

The construction creates a truth-setting gadget for each variable, a
satisfaction-testing gadget for each clause, and a garbage-collection gadget
for each pair of garbage elements.

### Truth setting

For each variable $`u_i`$, $`W`$ contains $`m`$ copies of each of its two
literals. These copies are the tips $`u_i[j]`$ and $`\bar{u}_i[j]`$, for
$`1 \le j \le m`$. Each variable also gets $`m`$ core elements $`a_i[j]`$ in
$`X`$ and $`m`$ core elements $`b_i[j]`$ in $`Y`$. The triples form two sets,
$`T_i^{\mathsf{t}}`$ and $`T_i^{\mathsf{f}}`$.

```math
\begin{aligned}
T_i^{\mathsf{t}}[j] &= (\bar{u}_i[j], a_i[j], b_i[j]) \\
T_i^{\mathsf{f}}[j] &= (u_i[j], a_i[j+1], b_i[j])
  \qquad \text{with } a_i[m+1] = a_i[1]
\end{aligned}
```

Only these triples contain the core elements of $`u_i`$. For each $`b_i[j]`$,
a matching must choose one of the two triples. If it chooses
$`T_i^{\mathsf{f}}[j]`$, that triple covers $`a_i[j+1]`$. The matching must
then choose $`T_i^{\mathsf{f}}[j+1]`$ to cover $`b_i[j+1]`$. The index
$`j+1`$ wraps to 1 after $`m`$. This choice propagates around the ring, so the
matching uses all of $`T_i^{\mathsf{f}}`$. If the matching chooses no triple
from $`T_i^{\mathsf{f}}`$, it uses all of $`T_i^{\mathsf{t}}`$.

Choosing $`T_i^{\mathsf{t}}`$ sets $`u_i`$ to true. These triples cover the
tips of $`\bar{u}_i`$ and leave the tips of $`u_i`$ free. Choosing
$`T_i^{\mathsf{f}}`$ sets $`u_i`$ to false. These triples cover the tips of
$`u_i`$ and leave the tips of $`\bar{u}_i`$ free. In each case, the free tips
correspond to the literal that the assignment makes true.

### Satisfaction testing

For each clause $`c_j`$, $`X`$ contains $`s_1[j]`$ and $`Y`$ contains
$`s_2[j]`$. The set $`C_j`$ contains one triple for each literal in $`c_j`$.

```math
\begin{aligned}
C_j = {} &\lbrace (u_i[j], s_1[j], s_2[j]) : u_i \in c_j \rbrace \\
  \cup {} &\lbrace (\bar{u}_i[j], s_1[j], s_2[j]) : \bar{u}_i \in c_j \rbrace
\end{aligned}
```

A matching must use one triple from $`C_j`$ to cover $`s_1[j]`$ and
$`s_2[j]`$. The triple must use a tip that the truth-setting triples leave
free. A triple in $`C_j`$ has such a tip if and only if its literal is true
under the assignment.

### Garbage collection

The truth-setting triples in a matching cover $`mn`$ tips. The clause triples
cover $`m`$ more, so $`m(n-1)`$ tips remain. For each of the $`m(n-1)`$
garbage pairs, the set $`G`$ contains a triple for each tip in $`W`$. Each
pair can therefore cover any remaining tip.

```math
\begin{aligned}
G = \lbrace\, &(u_i[j], g_1[k], g_2[k]),\ (\bar{u}_i[j], g_1[k], g_2[k]) : \\
  &1 \le i \le n,\ 1 \le j \le m,\ 1 \le k \le m(n-1) \,\rbrace
\end{aligned}
```

### Sizes

$`T`$ is the union of the sets $`T_i^{\mathsf{t}}`$ and $`T_i^{\mathsf{f}}`$
for all variables. $`C`$ is the union of the sets $`C_j`$ for all clauses.
The triples in $`T`$, $`C`$, and $`G`$ form $`M`$.

| Set | Elements | Size |
|-----|----------|------|
| $`W`$ | $`u_i[j]`$ and $`\bar{u}_i[j]`$ | $`2mn`$ |
| $`X`$ | $`a_i[j]`$, $`s_1[j]`$, and $`g_1[k]`$ | $`mn + m + m(n-1) = 2mn`$ |
| $`Y`$ | $`b_i[j]`$, $`s_2[j]`$, and $`g_2[k]`$ | $`mn + m + m(n-1) = 2mn`$ |
| $`M`$ | The triples in $`T`$, $`C`$, and $`G`$ | $`2mn + 3m + 2m^2n(n-1)`$ |

The reduction gives $`q = 2mn`$ and $`|M| = 2mn + 3m + 2m^2n(n-1)`$. The
construction takes $`O(n + |M|)`$ time, which is polynomial in $`n`$ and
$`m`$.

### Correctness

If the formula has a satisfying assignment, choose $`T_i^{\mathsf{t}}`$ for
each true variable and $`T_i^{\mathsf{f}}`$ for each false variable. For each
clause, choose the triple for its first true literal. Tips from different
clauses have different indices, so these choices use distinct tips. Assign
each tip that remains to a different garbage pair. `Reduction::Forward`
builds this matching.

If the instance has a matching and $`m`$ is positive, set $`u_i`$ to true if
the matching uses $`T_i^{\mathsf{t}}`$ and to false if it uses
$`T_i^{\mathsf{f}}`$. Each clause triple in the matching uses a free tip.
The corresponding literal is true, so the assignment satisfies the clause.
`Reduction::Backward` builds this assignment.

If the formula has no clauses, the instance has no elements or triples. The
empty matching covers every element, and every assignment satisfies the
formula. `Reduction::Backward` sets all variables to false in this case.

With `-solve`, the program searches for a matching. If it finds one, it
checks that the matching covers each element once. It then applies
`Reduction::Backward` and checks that the assignment satisfies every clause.

## Requirements

- CMake 3.28 or later and Ninja.
- A C++23 compiler and standard library. Use GCC 14 or later, Clang 19 or
  later with a compatible standard library, or Apple Clang 17 or later
  (Xcode 16.3 or later).
- An internet connection for the first configuration. CMake downloads CLI11,
  Catch2, and reproc and checks the hash of each archive.
- clang-format and clang-tidy for code checks. Doxygen 1.9.8 or later for the
  API reference. These tools are optional for a release build.

On macOS, install the command-line tools and use Homebrew for CMake and Ninja.

```bash
xcode-select --install
brew install cmake ninja
```

Ubuntu 24.04 uses GCC 13 by default. Install GCC 14 and select it when you
configure the build.

```bash
sudo apt install g++-14 cmake ninja-build
cmake --preset release -DCMAKE_CXX_COMPILER=g++-14
```

Debian 13 and Fedora 40 include GCC 14. On Fedora or Arch Linux, use the
package manager to install the compiler and build tools.

```bash
sudo dnf install gcc-c++ cmake ninja-build    # Fedora
sudo pacman -S gcc cmake ninja                # Arch Linux
```

If you use [mise](https://mise.jdx.dev), run `mise install` to install CMake,
Ninja, and [just](https://just.systems).

## Build

```bash
cmake --preset release
cmake --build --preset release
```

The build puts `sat3dm` in `build/release/bin`. To install it in
`~/.local/bin`, run this command.

```bash
cmake --install build/release --prefix ~/.local
```

The recipe `just build` configures and builds the project. Use `just run` to
build the project and run the program.

```bash
just run reduce -in examples/satisfiable.cnf
```

## Usage

```bash
sat3dm reduce -in <file> [-solve] [-show gadgets|all|none] [options]
sat3dm explain <code>
```

Each command accepts `-help`.

### `reduce`

| Option | Use |
|--------|-----|
| `-in <file>` | Read the 3SAT formula in DIMACS CNF. This option is required. |
| `-solve` | Search for a matching. If the search finds one, use it to find a satisfying assignment. |
| `-show <listing>` | Use `gadgets` to list T and C and summarize G. Use `all` to also list G or `none` to omit the triple listing. The default is `gadgets`. |
| `-limit <n>` | Show at most n triples in each listing. The default is 200. |
| `-max-triples <n>` | Build an instance with at most n triples. The default is 10,000,000. The reduction rejects instances above 4,294,967,295 triples. |
| `-max-choices <n>` | Stop with an error if the search needs more than n choices. The default is 10,000,000. |
| `-out <file>` | Write the output to a file as plain text with Unicode symbols. |
| `-verbose` | Show each diagnostic in full when several diagnostics share a code. |

A search choice is an attempt to add one triple to a partial matching.
The output uses indices that start at 1. If the output uses color, W, X, and Y
each have a different color.

The command returns exit status 0 on success, including when the solver finds
that the formula is unsatisfiable. It returns exit status 1 on error, such as
an invalid input file or a limit that stops the reduction or search.

### Input format

The input uses DIMACS CNF. The following file has two clauses.

```text
c (u1 or not u2 or u3) and (not u1 or u2 or u3)
p cnf 3 2
1 -2 3 0
-1 2 3 0
```

- The parser treats a line as a comment if its first word starts with `c`.
- Put the problem line `p cnf <variables> <clauses>` before the clauses.
- Write each clause as a list of nonzero integers. Use `k` for the variable uₖ
  and `-k` for its negation, where k is positive. End each clause with `0`.
  A clause can continue on the next line.
- The parser stops at a line whose first word is `%`. SATLIB files use this
  marker.

Each clause must contain exactly three distinct literals. A variable and its
negation count as distinct literals.

### Diagnostics

The parser collects diagnostics as it reads the file. It checks for unknown
variables and repeated literals only in complete clauses that contain three
valid integer tokens. These checks also require a valid problem line. The
output shows each diagnostic with the relevant source lines or groups
diagnostics that share a code.

```console
$ sat3dm reduce -in examples/errors.cnf
█ error[E0005]: clause must contain exactly three literals
  --> examples/errors.cnf:4:1
  3 │ 1 -2 3 0
    │
  4 │ 1 2 0
    │ ∿∿∿∿∿
    │ ↑ this clause has 2 literals
  5 │ 1 -2 5 0

█ error[E0008]: unknown variable
  --> examples/errors.cnf:5:6
  4 │ 1 2 0
    │
  5 │ 1 -2 5 0
    │      ∿
    │      ↑ the problem line declares only 3 variables
  6 │ 2 -3 2 0

█ error[E0009]: repeated literal
  --> examples/errors.cnf:6:6
  5 │ 1 -2 5 0
    │
  6 │ 2 -3 2 0
    │      ∿
    │      ↑ this literal occurs earlier in the same clause
  7 │ 

error: input has 3 errors
```

Run `sat3dm explain <code>` to see what the code means and how to correct
the error.

| Code | Error |
|------|-------|
| E0001 | missing problem line |
| E0002 | invalid problem line |
| E0003 | repeated problem line |
| E0004 | invalid literal |
| E0005 | clause must contain exactly three literals |
| E0006 | clause lacks a final 0 |
| E0007 | wrong number of clauses |
| E0008 | unknown variable |
| E0009 | repeated literal |

### Examples

| File | Contents |
|------|----------|
| `examples/satisfiable.cnf` | Two clauses over three variables. |
| `examples/unsatisfiable.cnf` | All eight clauses that use three distinct variables. No assignment satisfies them. |
| `examples/errors.cnf` | Three clauses with errors in length, variable number, or repeated literals. |

## Design

The project has three libraries and one executable.

| Part | Contents |
|------|----------|
| `core` | 3SAT formulas and DIMACS parsing, 3DM instances and solving, the reduction, and diagnostics. |
| `presentation` | The text of the reduction and matching, with styles for terminal output. |
| `cli` | The commands, options, and help pages. The library uses CLI11 to parse arguments. |
| `sat3dm` | The executable, which calls the `cli` library. |

- W, X, and Y use distinct enumeration types. The compiler rejects a triple
  that uses an element of X in the place of an element of Y.
- `Layout` maps each name to an index. The C++23 multidimensional subscript
  lets the code use names such as `l.a[i, j]` and `l.not_u[i, j]`.
- The triples have a fixed order. The reduction uses the ID of a triple to
  find its gadget and position without a lookup table.
- `sat::Check` and `dm::Check` produce `sat::Model` and
  `dm::VerifiedMatching`, respectively. The two maps take these types and
  require a result that a check accepts for the same formula or instance.
- The solver uses Algorithm X with dancing links. It stores the nodes in flat
  arrays. Each triple has three nodes, so the arrays need no spacers.

The header comments use the Javadoc style of Doxygen. The API reference uses
this README as its main page. Run `just docs` to build the reference and open
`build/docs/html/index.html` to read it.

## Development

Each CMake preset builds in a separate directory, `build/<preset>`.

| Preset | Build |
|--------|-------|
| `release` | Build with optimization. |
| `debug` | Build with debug information. |
| `sanitize` | Build with debug information, AddressSanitizer, and UndefinedBehaviorSanitizer. |
| `lint` | Build in release mode with clang-tidy. Build the API reference. Treat warnings as errors. |
| `docs` | Build the API reference only. |

Each preset except `docs` compiles each header on its own. This checks that
each header includes what it uses. A workflow preset configures the project,
builds it, and runs its tests in one command.

```bash
cmake --workflow --preset release
```

| Recipe | Steps |
|--------|-------|
| `just build` | Configure the project if necessary, then build it. To select a different preset, use a command such as `just preset=debug build`. |
| `just test` | Build the project and run the tests. The recipe passes its arguments to CTest. |
| `just verify` | Check the format and run the `release` workflow. |
| `just sanitize` | Check the format and run the `sanitize` workflow. |
| `just lint` | Check the format and run the `lint` workflow. |
| `just docs` | Build the API reference. |
| `just format` | Format the C++ files with clang-format. |

CTest runs each Catch2 test case as one test. Each test has the label of its
suite.

- `domain` tests formulas, 3DM instances, the solver, and the reduction. It
  checks the reduction on every formula with two variables and up to three
  clauses and on every formula with three variables and up to two clauses.
  It also checks 300 random formulas and compares the solver with an
  exhaustive search on 400 random instances.
- `presentation` tests diagnostics and styles for terminal output.
- `verification` compares the full output of the program with the files in
  `tests/expected`. It also checks include guards and the layout of the
  source files.

```bash
just test -L domain
just test -R 'CLI output'
```

To select a compiler or change other build options, add presets to
`CMakeUserPresets.json`. Git ignores this file.

The `.vscode` folder sets up Visual Studio Code with clangd, which reads the
compile commands of the `release` preset. Build that preset first. Use clangd
22 or later. Earlier versions show doc comments as plain text, without
separate sections for parameters and return values.

Doc comments write math in the same syntax as this README. GitHub renders it,
Doxygen renders it with MathJax, and clangd shows each formula as code.

## References

- M. R. Garey and D. S. Johnson. *Computers and Intractability: A Guide to the
  Theory of NP-Completeness.* W. H. Freeman, 1979. Section 3.1.2, Theorem 3.2.
- R. M. Karp. "Reducibility Among Combinatorial Problems." In *Complexity of
  Computer Computations*, pages 85–103. Plenum Press, 1972.
- D. E. Knuth. *The Art of Computer Programming*, Volume 4B, Section 7.2.2.1,
  "Dancing links." Addison-Wesley, 2022.
- [DIMACS CNF](https://www.cs.ubc.ca/~hoos/SATLIB/Benchmarks/SAT/satformat.ps),
  the input format of the SATLIB benchmarks.

## License

This project uses the [MIT License](LICENSE).
