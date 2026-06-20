<div align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset=".github/assets/banner-dark.svg" />
    <img src=".github/assets/banner-light.svg" alt="sat3dm" width="100%" />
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
    <sub>A C++23 implementation of the Garey and Johnson reduction from 3SAT to three-dimensional matching.</sub>
  </p>
  <p>
    <a href="#first-run">First run</a>,
    <a href="#build-from-source">Build</a>,
    <a href="#construction-steps">Construction</a>,
    <a href="#cli-options">CLI reference</a>,
    <a href="https://hadronomy.github.io/sat3dm/">API reference</a>,
    <a href="#contribute">Development</a>,
    <a href="#sources">References</a>
  </p>
  <hr />
</div>

You give `sat3dm` a formula with clauses that must all be true. Each
clause gives you three ways to make it true. Can you choose one value,
true or false, for each variable so that every clause is true at once?

To find out, `sat3dm` turns the formula into a matching problem. It
defines a list of allowed triples, or groups of three elements.
A matching selects triples that cover every element exactly once. With
`-solve`, the program searches for a matching and reads the values from
the triples it selects. If it exhausts the search, it reports that the
formula is unsatisfiable. If a limit stops the search early, the program
reports an error and gives no verdict.

Start with <a href="#first-run">the two-clause example</a> or go to the
<a href="#construction-steps">construction</a>,
<a href="#correctness-proof">proof</a>, or
<a href="#cli-options">command-line options</a>.
The [C++ API reference](https://hadronomy.github.io/sat3dm/) covers the
types and functions behind the command.

<a name="first-run"></a>

## Run one formula

The example has three variables. The first clause is true if variable 1
is true, variable 2 is false, or variable 3 is true. The second clause is
true if variable 1 is false, variable 2 is true, or variable 3 is true.

After you <a href="#build-from-source">build sat3dm</a>, run these commands
from the project directory. The first puts the release executable on your
shell's search path for this session. The second solves the example.
`-show none` omits the list of allowed triples.

```bash
export PATH="$PWD/build/release/bin:$PATH"
sat3dm reduce -in examples/satisfiable.cnf -solve -show none
```

The command exits with status 0 and prints this verdict.

```text
satisfiable  u₁ = 1  u₂ = 1  u₃ = 1
```

The program prints `1` for true and `0` for false. With all three
variables true, variable 1 makes the first clause true and variable 2
makes the second true. The lines above the verdict show which triples
made that choice of values possible.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset=".github/assets/output-solve-dark.svg" />
  <img src=".github/assets/output-solve-light.svg" alt="Terminal output for the two-clause example. The matching selects 12 of 66 allowed triples and covers all 36 elements. Clause 1 uses u₁[1] and clause 2 uses u₂[2]. The verdict is satisfiable with all three variables true." />
</picture>

<a name="build-from-source"></a>

## Build and install

Use CMake 3.28 or later, Ninja, and a compiler with a C++23 standard
library. The project tests GCC 14 on Ubuntu 24.04 and Apple Clang 17
on macOS. Its lint job uses Clang 22 with the libstdc++ of GCC 14. CMake tests the
required language and library features when it configures the build.
See the [compiler check](cmake/CheckCompiler.cmake).

The first configuration downloads CLI11, the library that reads command-line
options. The release preset enables tests by default. With tests enabled,
CMake also needs a C compiler and downloads Catch2 and reproc. CMake
checks the hash of each download.

From the project directory, configure and build the release preset.

```bash
cmake --preset release
cmake --build --preset release
```

If your system defaults to an older compiler, select one when you configure.
For example, on Ubuntu 24.04 with GCC 14 installed, set
`-DCMAKE_C_COMPILER=gcc-14` and `-DCMAKE_CXX_COMPILER=g++-14` on the first command.
If you already configured this build with another compiler, add `--fresh`.

The executable is `build/release/bin/sat3dm`. To install a copy in
`build/install/bin`, run this command from the project directory.

```bash
cmake --install build/release --prefix "$PWD/build/install"
```

To use the installed copy from other directories, choose a prefix such
as `~/.local` and put its `bin` directory on your shell's search path.

## The two problems

The example's verdict gives an assignment, one value for each variable.
A literal is a variable or its negation. Variable 2 and its negation
are distinct literals with opposite truth values. If variable 2 is true,
its negation is false.

A clause is true if at least one of its literals is true. In clause 1,
the negation of variable 2 is false under the example's assignment,
and the other two literals make the clause true. An assignment that
makes every clause true is a satisfying assignment. In 3SAT, each
clause has three distinct literals, and the question is whether a
satisfying assignment exists.

In three-dimensional matching (3DM), the choices are triples. Suppose the
three sets of elements are `{w1, w2}`, `{x1, x2}`, and `{y1, y2}`, and the
allowed triples are `(w1, x1, y1)`, `(w1, x2, y2)`, and `(w2, x2, y2)`.
Selecting the first triple covers `w1`, `x1`, and `y1`. This rules out
the second triple because it also contains `w1`. The last triple covers
the other three elements, so the first and last triples form a matching.

In general, a 3DM instance has three disjoint sets $`W`$, $`X`$, and $`Y`$,
each with $`q`$ elements. Each element belongs to one set. The set $`M`$
contains the allowed triples, which take one element each from $`W`$,
$`X`$, and $`Y`$, in that order. A matching chooses $`q`$ triples from $`M`$
so that every element in the three sets occurs exactly once.

A reduction translates one problem into another and preserves the yes-or-no
answer. Here, the formula has a satisfying assignment if and only if the
constructed 3DM instance has a matching. To carry the formula into 3DM,
the allowed triples must enforce both parts of the original question.
The matching must choose one value for each variable, and those values
must make every clause true.

<a name="construction-steps"></a>

## The construction

A gadget is a group of triples that imposes one constraint. In this
construction, a truth-setting gadget fixes the value of one variable.
A satisfaction-testing gadget requires a true literal in one clause.
One garbage-collection gadget lets the matching cover the elements that
remain after those choices. [Garey and Johnson, Theorem 3.2](https://perso.limos.fr/~palafour/PAPERS/PDF/Garey-Johnson79.pdf#page=31).

Write $`n`$ for the number of variables and $`m`$ for the number of clauses.
Use $`i`$ for a variable index and $`j`$ for a clause index, both starting
at 1. Write $`u_i`$ for variable $`i`$, $`\bar{u}_i`$ for its negation, and
$`c_j`$ for clause $`j`$. Start with a formula with at least one clause
so that each ring has at least one index.

### Truth setting

Since two clauses can use the same literal, give each literal a copy
at each clause index. This element of $`W`$ is a tip. The positive tip
is $`u_i[j]`$ and the negative tip is $`\bar{u}_i[j]`$. Both exist at
every clause index, even where neither literal occurs.

To keep the value consistent across these copies, give each variable a
ring of core elements. At index $`j`$, the core elements are $`a_i[j]`$ in
$`X`$ and $`b_i[j]`$ in $`Y`$. Only truth-setting triples contain core
elements. The first coordinate of each triple is a tip. The other two
coordinates connect the choice at one index to the next.

For variable 1 in the example, the two triples that can cover `b₁[1]`
are `(ū₁[1], a₁[1], b₁[1])` and `(u₁[1], a₁[2], b₁[1])`. The second
triple uses `a₁[2]` already, so the triple that uses `a₁[2]` to cover
`b₁[2]` is no longer available. The only way left to cover `b₁[2]` is
`(u₁[2], a₁[1], b₁[2])`. Its second coordinate wraps back to `a₁[1]`,
which completes the ring.

In general, let $`j^+`$ be the index after $`j`$, with 1 after $`m`$.
The true triple $`T_i^{\mathsf{t}}[j]`$ uses the current $`a`$ element.
The false triple $`T_i^{\mathsf{f}}[j]`$ uses the next one.

```math
\begin{aligned}
T_i^{\mathsf{t}}[j] &= (\bar{u}_i[j], a_i[j], b_i[j])
\\ T_i^{\mathsf{f}}[j] &= (u_i[j], a_i[j^+], b_i[j])
\end{aligned}
```

For each variable, $`T_i^{\mathsf{t}}`$ is the set of its true triples
and $`T_i^{\mathsf{f}}`$ is the set of its false triples. Together these
two sets form the truth-setting gadget for variable $`i`$. Let $`T`$
be the set of all truth-setting triples.

Every $`b_i[j]`$ forces a choice between its true and false triples.
If a matching chooses a false triple, its use of $`a_i[j^+]`$ forces the
next choice to be false too. The same constraint applies around the ring,
so one false choice forces all the false triples. If the matching uses
no false triple, it must choose all the true triples. Either complete
choice covers every core element once, because it uses each index for
$`b_i`$ and each index for $`a_i`$ once.

A tip is free at this stage if the selected truth-setting triples leave
it uncovered. The true triples cover the negative tips and leave the
positive tips free, as the example shows with `u₁[1]` and `u₁[2]`.
The false triples cover the positive tips and leave the negative tips
free. The tips still available after truth setting therefore belong to
the literals that the chosen values make true.

### Satisfaction testing

The clause pair for clause 1 consists of `s₁[1]` in $`X`$ and `s₂[1]`
in $`Y`$. Only clause 1's three triples contain these elements. Each
triple contains the pair and the tip of one literal at index 1.
Covering the pair requires one of these triples with a free tip.
The example uses `(u₁[1], s₁[1], s₂[1])` for clause 1.

For clause $`c_j`$, the clause pair is $`s_1[j]`$ in $`X`$ and $`s_2[j]`$
in $`Y`$. Its satisfaction-testing gadget $`C_j`$ contains the following
clause triples. Let $`C`$ be the set of all clause triples.

```math
\begin{aligned}
C_j = {} &\lbrace (u_i[j], s_1[j], s_2[j]) \mid u_i \in c_j \rbrace
\\ {} \cup {} &\lbrace (\bar{u}_i[j], s_1[j], s_2[j]) \mid \bar{u}_i \in c_j \rbrace
\end{aligned}
```

Clause 2 in the example uses the free tip `u₂[2]`. Both clauses also
contain variable 3. If both clauses choose that literal, they use
different tips, `u₃[1]` and `u₃[2]`. The clause index keeps the two
choices from competing for the same tip.

### Garbage collection

The example starts with 12 tips. Truth setting covers six, and the
two clause triples cover two more. The four tips still free are
`u₁[2]`, `u₂[1]`, `u₃[1]`, and `u₃[2]`. Give each of them a garbage
pair. Each pair adds one element to $`X`$ and one to $`Y`$. Its allowed
triples let it cover any tip, so any pairing of the free tips will work.

In general, the two signs give $`2mn`$ tips. Truth setting covers
$`mn`$, and satisfaction testing covers $`m`$ more, leaving $`m(n-1)`$
free tips. Number the garbage pairs with an index $`k`$ from 1 to
$`m(n-1)`$. Pair $`k`$ contains $`g_1[k]`$ in $`X`$ and $`g_2[k]`$ in
$`Y`$. The single garbage-collection gadget $`G`$ contains one garbage
triple for every combination of a pair and a tip.

```math
\begin{aligned}
G = \lbrace\, &(u_i[j], g_1[k], g_2[k]),\ (\bar{u}_i[j], g_1[k], g_2[k])
\\ &\mid 1 \le i \le n,\ 1 \le j \le m,\ 1 \le k \le m(n-1)\,\rbrace
\end{aligned}
```

### Size of the instance

The set of allowed triples is $`M = T \cup C \cup G`$. In the example,
three truth-setting gadgets give 12 triples. Two satisfaction-testing
gadgets give six more. The four garbage pairs can each use any of the
12 tips, so $`G`$ gives 48 triples. The program reports 66 allowed
triples. The matching selects 12 of them to cover 36 elements.

| Set | What it contains | Size |
| --- | --- | --- |
| $`W`$ | Two tips per variable and clause index | $`2mn`$ |
| $`X`$ | One $`a`$ element per variable and clause index, plus $`s_1`$ and $`g_1`$ elements | $`mn + m + m(n-1) = 2mn`$ |
| $`Y`$ | One $`b`$ element per variable and clause index, plus $`s_2`$ and $`g_2`$ elements | $`mn + m + m(n-1) = 2mn`$ |
| $`M`$ | Two truth-setting triples per variable and clause index, three per clause, and one per garbage pair and tip | $`2mn + 3m + 2m^2n(n-1)`$ |

The construction takes $`O(n + \lvert M \rvert)`$ time after parsing.
The bound grows as a polynomial in the numbers of variables and
clauses. The program builds tips even for variables that never occur,
so a short input file can declare a large $`n`$ and describe a large
construction.

<a name="correctness-proof"></a>

### Why the reduction works

#### From a satisfying assignment to a matching

Choose the true triples for each true variable and the false triples
for each false variable. These choices cover the core elements and
leave a free tip at every clause index for each true literal.

Since the assignment satisfies the formula, each clause has a true
literal. Select one clause triple for such a literal in each clause.
These triples cover the clause pairs and use different tips because
their clause indices differ. Match each remaining free tip with a
different garbage pair. Every element now belongs to exactly one
selected triple.

The forward map, `Reduction::Forward`, chooses the first true literal
in each clause in input order. It then takes the remaining tips in
$`W`$ index order and pairs them with successive garbage pairs.
Any choice of one true literal per clause and any pairing of the
remaining tips with the garbage pairs gives a matching.

#### From a matching to a satisfying assignment

For a formula with at least one clause, read each variable's value
from the matching's choice of true or false triples. The ring forces
that choice to be consistent for all clause indices. Each clause
pair is covered by a clause triple whose tip the truth-setting triples
leave free. That tip belongs to a true literal, so the assignment
satisfies the clause. Since this holds for every clause, the assignment
satisfies the formula.

The backward map, `Reduction::Backward`, reads the truth-setting
triple at the first clause index for each variable. A single assignment
can give several matchings because a clause can have more than one
true literal and garbage pairs can exchange tips. If you send the
recovered assignment through the forward map, it can pick a different
matching.

If the formula has no clauses, every assignment satisfies it. The
instance has no elements to cover, so the empty selection is a
matching. In this case, `Reduction::Backward` sets every variable to
false.

For 3DM, the selected triples serve as a certificate, evidence that
the answer is yes. A checker counts how many times the selection covers
each element. This puts 3DM in NP, the class of yes-or-no problems
whose yes answers have certificates of polynomial size. A deterministic
checker can verify these certificates in polynomial time. Every problem
in NP reduces to 3SAT in polynomial time, so the reduction from 3SAT
also makes 3DM NP-complete. Karp first proved the NP-completeness of
3DM in 1972.
[Karp, *Reducibility Among Combinatorial Problems*](https://www2.seas.gwu.edu/~simhaweb/champalg/tsp/papers/KarpOriginal.pdf),
[Garey and Johnson, Theorem 3.2](https://perso.limos.fr/~palafour/PAPERS/PDF/Garey-Johnson79.pdf#page=31).

## Search and results

The construction builds the allowed triples. To find a matching among
them, the solver treats every element of $`W`$, $`X`$, and $`Y`$ as an
item to cover. Each allowed triple is an option that covers three items.
A selection that covers each item once is an exact cover.

The solver uses Knuth's Algorithm X. It picks an uncovered item with
the fewest available options and tries a triple that covers it. If an
item runs out of options, the search undoes a choice and tries the next
option. This is backtracking. The solver uses dancing links, a data
structure that removes conflicting options and restores them on
backtracking. It stores the links as indices in flat arrays. The
three nodes of each triple sit next to each other, so the solver can
find the other nodes in a triple by their indices.
[Knuth, *Dancing Links*](https://arxiv.org/abs/cs/0011047).

Each attempt to add a triple counts as one search choice, even if the
solver later undoes it. A search can finish with its last allowed choice.
If it needs another choice after using its budget, it reports an error.

| Search result | What the command does | Exit status |
| --- | --- | --- |
| Matching found | Checks exact coverage, reads the assignment, and checks that every clause is true before printing `satisfiable`. | 0 if both checks pass |
| Search exhausted | Prints `unsatisfiable` because no matching exists. | 0 |
| Search limit reached | Reports an error and gives no verdict. | 1 |
| Instance too large for the solver | Reports an error before the search starts and gives no verdict. | 1 |

The solver uses $`O(q + \lvert M \rvert)`$ memory. It uses one root node,
$`3q`$ item headers, and three nodes per allowed triple. It numbers these
nodes with 32-bit indices, so it accepts at most $`2^{32} - 1`$ of them:
$`1 + 3q + 3\lvert M \rvert \le 2^{32} - 1`$. An instance can fit the
construction's triple limit and still need more nodes. The solver checks
the count before it allocates any memory.

The garbage triples set the largest formula that the program can solve.
The [uf20-91 set of SATLIB](https://www.cs.ubc.ca/~hoos/SATLIB/benchm.html)
has 1000 random satisfiable formulas with 20 variables and 91 clauses.
Each formula gives 6,297,473 allowed triples. With the default limits,
the program solves all 1000 on an Apple M4, in 0.8 seconds at the
median, 4 seconds at most, and under 300 MB of memory.
[`examples/satlib`](examples/satlib) holds the first five, and the tests
solve them. The smallest unsatisfiable set of SATLIB, uuf50-218, gives
232,890,054 triples per formula, which is more than the default limit.

<a name="cli-options"></a>

## Command-line reference

To run the example with the default listing, use this command from the
project directory.

```bash
sat3dm reduce -in examples/satisfiable.cnf
```

`reduce` requires `-in` followed by a file path. The other options are
optional. Without `-solve`, the command builds the instance and exits
without a verdict. The `explain` command takes a diagnostic code, such as
`E0005`. Use `-help` or `--help` after either command to see its options.

```bash
sat3dm reduce -help
sat3dm explain --help
```

| Option for `reduce` | Effect |
| --- | --- |
| `-in FILE` | Read a formula in DIMACS CNF, the text format described below. Required. |
| `-solve` | Search for a matching and, if found, recover a satisfying assignment. |
| `-show gadgets` | List truth-setting and clause triples and give the count of garbage triples. This is the default. |
| `-show all` | Include the garbage triples in the listing, subject to the listing limit. |
| `-show none` | Omit the allowed-triple listing. The formula, instance size, and search output still appear. |
| `-limit N` | Display at most `N` triples across the allowed-triple groups. Apply the same budget separately to the matching summary. The default is 200 per listing. |
| `-max-triples N` | Reject the construction if it needs more than `N` triples. The default is 10,000,000. The construction also rejects counts above 4,294,967,295. |
| `-max-choices N` | Let the search try up to `N` choices. The default is 10,000,000. |
| `-out FILE` | Write normal output to a file in plain text with Unicode symbols. |
| `-verbose` | Show each distinct diagnostic in full when several share a code. |

Normal output goes to standard output unless you use `-out`.
Diagnostics and other error messages go to standard error in either
case. The CLI names variables, clauses, and elements from 1. An error
about an invalid matching can show a raw triple ID, which starts at 0.
When the terminal uses color, each of $`W`$, $`X`$, and $`Y`$ has
its own color.

Exit status 0 means the command completed successfully. That includes
an `unsatisfiable` verdict. Exit status 1 means an error, such as an
invalid file or a construction or search that exceeds its limit.
An error gives no verdict.

The [unsatisfiable example](examples/unsatisfiable.cnf) contains all
eight ways to choose the signs of its three literals. Each assignment
makes one of those clauses false. From the project directory, run the
search on that file to see the `unsatisfiable` verdict and exit status 0.

```bash
sat3dm reduce -in examples/unsatisfiable.cnf -solve -show none
```

### Input format

DIMACS CNF is a text format for formulas in conjunctive normal form.
In this form, all clauses must be true, and each clause needs at least
one true literal. Here is the [two-clause example](examples/satisfiable.cnf).

```text
c (u1 or not u2 or u3) and (not u1 or u2 or u3)
p cnf 3 2
1 -2 3 0
-1 2 3 0
```

The problem line `p cnf 3 2` declares three variables and two clauses.
In the next line, `1 -2 3` means variable 1, the negation of variable 2,
or variable 3. The `0` ends the clause. See the [DIMACS format description](https://www.cs.ubc.ca/~babic/doc/dimacs_cnf.pdf)
for the general format.

- Put one problem line, `p cnf <variables> <clauses>`, before any clauses.
  Use nonnegative integer counts. The variable count must be at most
  2,147,483,647, and the clause count must match the number of clauses
  that end in `0`.
- Write exactly three distinct literals per clause. For a variable number
  `k` from 1 to the declared variable count, write `k` for the variable
  and `-k` for its negation. Both can occur in the same clause.
- End each clause with `0`. A clause can span several lines, and one line
  can contain several clauses.
- To add a comment, start the line with `c`. The parser ignores blank
  lines and any line whose first word starts with `c`. It stops at a line
  whose first word is exactly `%`, as in SATLIB inputs.

<a name="repair-input"></a>

### Diagnose an input error

A diagnostic reports an input error. Its code names the kind of
error, and its label marks the relevant text and explains the problem.
Run these commands from the project directory to see the errors in
[the invalid example](examples/errors.cnf) and look up code `E0008`.

```bash
sat3dm reduce -in examples/errors.cnf
sat3dm explain E0008
```

The first command reports three diagnostics on standard error and
exits with status 1. The second command exits with status 0 and explains
that variable numbers must be within the declared count. On line 5,
replace `5` with `3` to fix `E0008`. The clause `1 -2 3 0` then uses
three distinct literals within the declared range.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset=".github/assets/output-errors-dark.svg" />
  <img src=".github/assets/output-errors-light.svg" alt="Three diagnostics for examples/errors.cnf. E0005 marks the two-literal clause on line 4. E0008 marks variable 5 on line 5. E0009 marks the second occurrence of literal 2 on line 6. The command reports a total of three errors." />
</picture>

The parser collects errors across the file. It checks variable bounds
and repeated literals only after it has a valid problem line and a
clause that ends in `0` with three accepted literal numbers. After
removing duplicate reports, the CLI groups diagnostics by code.
By default, if several share a code and the first has a label, the
CLI lists their locations together. Use `-verbose` for each full report.

To get repair advice for a code in the table, follow the
<a href="#repair-input">example with E0008</a> and substitute that code.

| Code | Title from `sat3dm explain` |
| --- | --- |
| E0001 | missing problem line |
| E0002 | invalid problem line |
| E0003 | repeated problem line |
| E0004 | invalid literal |
| E0005 | clause must contain exactly three literals |
| E0006 | clause lacks a final 0 |
| E0007 | wrong number of clauses |
| E0008 | unknown variable |
| E0009 | repeated literal |

## C++ API and development

The `sat3dm` executable calls the `cli` library, which uses CLI11 to
read the command and its options. For `reduce`, it calls into `core` to
parse the formula, build the instance, and, if requested, search for
a matching. The `presentation` library formats formulas, triples,
and results for the destination.

The core call path starts with `sat::ParseDimacs` and `reduce::Reduce`.
The reduction uses `reduce::Layout` to map element names to indices.
The C++23 subscript syntax lets the caller write `l.a[i, j]` or
`l.not_u[i, j]`. The sets `dm::W`, `dm::X`, and `dm::Y` have distinct
enum types, so index 0 in `X` names a different element from index 0
in `Y`. Formula and instance indices and triple IDs start at 0. The
reduction stores triples in a fixed order so that `Reduction::Role` can
recover the role from the ID by arithmetic. See the [parser](include/sat/dimacs.h),
[reduction](include/reduce/reduction.h), and [layout](include/reduce/layout.h).

`dm::Solve` returns the selected IDs if it finds a matching.
`dm::Check` checks the IDs and exact coverage and returns a
`dm::VerifiedMatching` for that instance. `Reduction::Backward` reads
the assignment from a verified matching of its own instance. In the
other direction, `Reduction::Forward` takes a `sat::Model` that
`sat::Check` accepted for the same formula. See the [solver](include/dm/solve.h),
[matching check](include/dm/instance.h), and [formula check](include/sat/formula.h).

<a name="contribute"></a>

### Build, test, and edit

To build the release preset and run all tests, run the workflow from
the project directory.

```bash
cmake --workflow --preset release
```

Each preset builds in its own directory, `build/<preset>`. The build
presets other than `docs` also compile each public header on its own
to make sure it includes what it uses.

| Preset | What it does |
| --- | --- |
| `release` | Builds with optimization. |
| `debug` | Builds with debug information. |
| `sanitize` | Builds with debug information and checks for memory errors and undefined behavior at run time. |
| `lint` | Builds in release mode with clang-tidy and warnings as errors, and builds the API reference. |
| `docs` | Builds the API reference only. Requires Doxygen 1.9.8 or later. |

To select a compiler or change build options, define a preset that
inherits from `release` in `CMakeUserPresets.json`. Git ignores that
file. See the [project presets](CMakePresets.json).

With [just](https://just.systems) installed, you can run the recipes in
the [justfile](justfile). For example, `just test` builds the project and
passes its arguments to CTest. To run only the `domain` suite, or only
the test that compares CLI output with the fixtures, run the relevant
command from the project directory.

```bash
just test -L domain
just test -R 'CLI output'
```

| Test label | What it covers |
| --- | --- |
| `domain` | The parser, solver, and reduction. The reduction tests enumerate formulas with two variables and one to three clauses, or three variables and one to two clauses. They also check 300 random formulas. The solver tests compare with exhaustive search on 400 random instances. |
| `presentation` | Diagnostic and terminal formatting. |
| `verification` | CLI output and exit statuses against the fixtures in `tests/expected`, plus source and header conventions. |

See the [reduction tests](tests/reduce_tests.cc) and [solver tests](tests/dm_tests.cc)
for the cases each comparison covers.

To build the API reference locally, run `just docs` from the project
directory, then open `build/docs/html/index.html`. This README is the
main page. The [published API reference](https://hadronomy.github.io/sat3dm/)
tracks the main branch.

For editor hovers, the project sets `Documentation.CommentFormat: Doxygen`
in [`.clangd`](.clangd). clangd reads the compilation database in
`build/release`, so configure the release preset before opening the
project in an editor. The project tested Doxygen comment formatting
with clangd 22.

Write math in doc comments with a dollar sign and backtick on each
side of an inline formula, as in $`q = 2mn`$. For a display formula,
use a fence labeled `math` and put each row separator at the start of
the next row. GitHub renders that syntax and clangd preserves the
formula as code. Doxygen's native math commands can disappear from
parameter and return text in the hover. The [Doxygen filter](cmake/DoxygenFilter.cmake)
converts the formulas when it builds the reference.

<a name="sources"></a>

## References

- Michael R. Garey and David S. Johnson. *Computers and Intractability:
  A Guide to the Theory of NP-Completeness*. W. H. Freeman, 1979.
  [Section 3.1.2, Theorem 3.2, pp. 50–53](https://perso.limos.fr/~palafour/PAPERS/PDF/Garey-Johnson79.pdf#page=31).
- Richard M. Karp. In *Complexity of Computer Computations*, pp. 85–103,
  1972. [*Reducibility Among Combinatorial Problems*](https://www2.seas.gwu.edu/~simhaweb/champalg/tsp/papers/KarpOriginal.pdf).
- Donald E. Knuth. [*Dancing Links*](https://arxiv.org/abs/cs/0011047), 2000.
  See also *The Art of Computer Programming*, Vol. 4B, §7.2.2.1, 2022.
- DIMACS. May 8, 1993. [*Satisfiability Suggested Format*, §2.1](https://www.cs.ubc.ca/~babic/doc/dimacs_cnf.pdf).

## License

This project uses the [MIT License](LICENSE).
