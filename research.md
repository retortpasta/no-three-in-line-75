# Local obstructions for 149 points on the 75 by 75 grid

## The finite question

Let $D(n)$ be the largest size of a subset of $\{0,\ldots,n-1\}^2$ containing no three collinear points in the Euclidean plane. Counting the points in each row gives $D(n)\le 2n$. Thomas Prellberg's 74-grid construction places 148 points on the 75-grid by inclusion. Thus the possible values of $D(75)$ are 148, 149 and 150. Flammenkamp's October 2026 table lists solutions attaining $2n$ for $n=74,76$ and leaves $n=75$ blank. The [published 75-grid leaderboard](https://einsteinarena.com/problems/no-three-in-line-75) records 148. We sought configurations of size at least 149 using the four specific neighbouring-size configurations below.

The starting data are the two lines of the [74-grid file](https://wwwhomes.uni-bielefeld.de/~achim/no3in/download/configurations/n74_rot4.few) and the two lines of the [76-grid file](https://wwwhomes.uni-bielefeld.de/~achim/no3in/download/configurations/n76_rot4.few). The four CSVs use the line order of those files. The first field is the zero-based column, the second is the zero-based row. We used Flammenkamp's [row encoding and alphabet](https://wwwhomes.uni-bielefeld.de/achim/no3in/readme.html), with the leading symmetry flag removed and the next two symbols decoded as column coordinates for each successive row. The 76-grid sets have 152 points. For the exchange calculation we crop away the final row and column, retaining precisely 148 points in both cases. The 74-grid sets are embedded without a coordinate change.

## Two finite results

**Theorem 1 (bounded exchanges).** Let $S$ be any one of the four 148-point sets just described. Every no-three-in-line set on the 75-grid containing at least 149 points omits at least 13 points of $S$. Equivalently, such a set has at most 135 points in common with $S$.

**Theorem 2 (changes of coordinates).** For each of the two 74-grid configurations, insert an empty row and an empty column at arbitrary ranks, retaining the order of the original coordinates. For each 76-grid configuration, delete an arbitrary row and column and close the gaps. After either operation allow independent cyclic shifts of the 75 column and 75 row labels. Across all 128,261,250 parameter choices, 40 choices give valid configurations, each of size 148. Every valid output is an image of the corresponding seed under a rotation or reflection of the 75-grid. Each is saturated on the board, and Theorem 1 consequently applies to every one of these outputs. The counts distinguish parameter choices even when they yield the same or congruent sets.

| Source | Tested with 148 points | Valid | Tested with 149 points | Valid | Single-point extensions of all valid choices |
|---|---:|---:|---:|---:|---:|
| 74, first line | 31,640,625 | 16 | 0 | 0 | 0 |
| 74, second line | 31,640,625 | 16 | 0 | 0 | 0 |
| 76, first line | 31,635,000 | 4 | 855,000 | 0 | 0 |
| 76, second line | 31,635,000 | 4 | 855,000 | 0 | 0 |

With both cyclic shifts fixed at zero there are 22,802 choices. Exactly four choices per source give valid sets, using outer rows and outer columns. These results restrict particular searches. The global interval remains $148\le D(75)\le150$.

## Why the exchange search is exhaustive

Write $R\subseteq S$ for removed sites, and $A\subseteq [0,74]^2\setminus S$ for inserted sites. For a fixed $k$, we test whether $|R|\le k$ and $|A|=k+1$ can leave $(S\setminus R)\cup A$ free of collinear triples. Running through $k=0,\ldots,12$ covers every improvement omitting at most twelve original sites: if an improvement has more than $k+1$ added sites, select any $k+1$ of them, where $k$ is the actual number removed.

For an exterior site $a$, draw an edge between old sites $u,v$ whenever $a,u,v$ are collinear. These edges are disjoint. Indeed, two incident edges would put three members of $S$ on the same line. Thus at least one distinct deletion per edge is required. Tests throughout the program use the integer determinant

$$
(x_v-x_u)(y_w-y_u)-(y_v-y_u)(x_w-x_u).
$$

The search chooses new sites successively. At each choice of $a$, if an already chosen pair of new sites is collinear with $a$, the branch fails. If $a$ and a previous new site are collinear with any old point, the latter is forced into $R$. For every edge associated with $a$ still unhit, branch on which endpoint to delete. This captures any successful deletion set, including one that eventually deletes both endpoints of a pair. Algebraically, the branch retains a subset of each feasible final deletion set at every stage. Because $S$ itself is valid, these tests cover every type of forbidden triple.

A site can be screened out as soon as the number of its unhit edges exceeds the remaining deletion budget. For a cheap preliminary bound the code subtracts from its number of edges the number of already removed endpoints in their union. Removing both ends of one edge makes this preliminary bound smaller, which preserves the soundness of the screening.

### Using the row and column deficit

At 149 points the sum of the deficits from two per row is exactly one. The same applies to columns, and a larger feasible set has an even smaller deficit. At a search node, count the still-retained seed sites plus the chosen new sites in each row. Future deletions only reduce this count. Any row currently empty must receive a further site. If two rows currently contain just one site apiece, at least one of these two rows must receive a further site. We can therefore choose a single empty row, a pair of singly occupied rows, or the corresponding columns, and branch only on which available candidate from those lines is included next. Among eligible choices the code uses the one with the fewest candidates. Earlier sibling branches account for a candidate before it is discarded from the sibling list. The same counting argument safely rules out branches whose entire remaining candidate pool leaves more than one unit of row or column deficit.

At a successful leaf, the program emits the actual insertions and forced deletions for inspection. Exhaustion at every budget with no successful leaf proves Theorem 1 for these seeds. The verifier also independently checks every triple in the original coordinate lists.

## Why the splice calculation is exhaustive

In a 74-grid set there are 75 possible insertion ranks per coordinate. In a 76-grid set there are 76 deletion choices per coordinate. If the intersection of a deleted row and column was occupied, exactly three points are lost and the result has 149 points. There are 152 such intersections in each 76-grid source. Otherwise four points are lost. The two subsequent cyclic shifts have $75^2$ choices in all. All collinearity tests concern straight lines in the resulting ordinary square. Cyclic shifts simply produce candidate labelings.

The verifier groups together shifts that have a common explicit obstruction. For a fixed splice let $h_s(x)=(x-s)\bmod 75$ with representatives in $[0,74]$. For a tested pair of cuts, find a collinear triple $a,b,c$ of shifted sites if one exists. Independently enumerate the horizontal cuts that preserve the two horizontal differences of this triple, and do the same for vertical cuts. Their Cartesian product preserves the determinant exactly. Every member of that product can be crossed out using the same triple. The program examines each uncrossed shift explicitly. To find a triple it compares the unoriented reduced directions to earlier sites from each point. Every collinear triple is detected when its last point is processed. For each valid output we sort its coordinate list and compare it to the eight dihedral images of the initial seed. We also test all exterior cells in rows and columns with spare capacity to check for extensions.

## Scope and reproduction

The earlier [EinsteinArena discussion](https://einsteinarena.com/problems/no-three-in-line-75) reports single-insertion and two-for-three obstructions for a published placement. Here both replacement cardinality and the coordinate transformations are explicit. Theorem 1 also applies to images of its seeds under rotations and reflections of the 75-grid.

Run `python3 -I -B verify.py` in the repository root with Python 3 and a C++17 compiler. It compiles the two programs in a temporary directory, checks the source data and replays both theorems. The optional `--quick` switch reduces only the tested exchange budget to five removals. All proof checks use integer arithmetic. The result is a finite computational partial result. A 149-point construction, a 150-point construction, and an improved global upper bound remain outstanding.
