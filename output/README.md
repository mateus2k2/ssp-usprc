# output-final — runs behind the thesis LaTeX tables

Copies (not moves) of the runs in `output/` that were checked, value by value,
against the published tables. `output/` is untouched. Run folders are renamed
`run-01` … `run-10` (originals were `1` … `10`); instance filenames are unchanged
so `scripts/results/latexTables.py` and `scripts/results/meanTimes.sh` work on them.

## Spreadsheet and validation

`Resultados-SSP-USPrC.xlsx` — built by `python3 scripts/results/buildSpreadsheet.py`
(or `make planilhaResultados`). It has only the six data tabs; the validation detail lives in
`validateRuns.py`, not in the file.

Layout (2026-10-08): every method block in every tab now uses the same column names.

| Columns | Meaning |
|---|---|
| `n`, `p`, `r` / `Instância` | the instance |
| `Máquinas`, `Ferramentas`, `Horizonte (dias)` | read from the instance and from the report header |
| the five counters | `Tarefas finalizadas`, `Tarefas prioritárias não finalizadas`, `Total de tarefas não finalizadas`, `Instâncias de troca`, `Trocas de ferramentas` |
| the solution block | `Média das melhores soluções iniciais`, `Melhor solução S*`, `Média da solução S`, `Desvio padrão da solução σ (%)`, `Tempo de execução (s)`, `Convergência (%)`, `Gap entre S0 e S* (%)` |

Blocks and tabs use the **names of the paper**: `PT-SSP-USPrC`, `HP`, `PLIM`, `AG` (the tabs are
`IPMTC II PT`, `IPMTC II AG`, `IPMTC II HP`). Single-run methods (HP, PLIM) fill S\* = S and σ = 0 and
leave the rest as `-`; the AG has no PTL, so its `Convergência (%)` is `-`; PLIM adds
`Limitante superior` at the end. Each grid tab closes with a **`Gap para o PT-SSP-USPrC (%)`** block,
`100 × (método − PT) / PT` per instance (negative = PT better), and the IPMTC II tabs of AG and HP
carry a `Gap de trocas para o PT-SSP-USPrC (%)` column.

In the IPMTC II tabs the objective columns are named **`Melhor FO Dang S*`**, **`Média FO Dang S`**
and **`FO Real`**, because there S\*/S are computed with the Beezao weights (profit 0, switch 1,
priority 30) and not with the thesis weights — the grid tabs' `Melhor solução S*` is the thesis
objective, so the two would not mean the same thing under one name.

`Convergência (%)` counts `PTL = -1` as 0: that value means no temperature-swap round ever improved
the initial solution, so 0 % of the PTL budget was used. The original sheet showed -0,2 for those
rows (27 of them, all in Dang reproduzidas).

`--values reported --compare <dir>` still reproduces the Google Sheet: the comparison matches blocks
and columns by name (`SHEET_BLOCK`/`SHEET_ALIASES` map the new names onto the sheet's old ones), so the new columns are reported as "no column in the sheet" instead of shifting anything.
With the current runs the only differences are the ones we introduced on purpose (the Dang
convergence above, the rerun GA and practitioner values) plus the 7 corrupted Different Toolset
Practitioner cells of the sheet.

**Two things the new columns expose:**

- `Ferramentas` is the number of distinct tools in each instance, which is *not* what the paper's
  `|F|` column shows for every group. For n = 15, 20 and 25 the three instances of a group differ
  (188/290/206, 199/236/184, 232/276/244) and the paper printed the p = 0,50 one; from n = 399 up the
  paper printed the `t=` field of the file name, which is a few tools short of the real count
  (4431 against 4460 at n = 1236).
- `Horizonte` is **per instance** in the IPMTC II set (delta*, 242 to 1160 minutes) and **no run of
  any method has an unsupervised period** there. Line 2 of every report says both, in one layout:

  ```
  <horizon in whole days>;<unsupervised start>;<minutes per day>;<horizon in minutes>
  ```

  The fourth field is the authoritative horizon, and `unsupervised start == minutes per day` is how
  "no unsupervised period" is written. So the IPMTC II reports all read `0;1440;1440;H`: zero whole
  days because delta* is shorter than a day, no unsupervised period, and H the real horizon.

### Report headers standardized, 2026-11-04

The fourth field was added to the sources in September 2026, so the folders rerun after that date
(every GA and practitioner folder) already had it, while the PT and Gurobi folders still carried the
old three-field header. The PT ones were the worst of the two, because in the Beezao set the second
field is the horizon and not the unsupervised start: reading `1;1068;1440` as "one day, shift starts
at minute 1068" is what produced the wrong claim, in an earlier version of this README, that the PT
had used a different horizon from the GA and the practitioner. **It had not.**

All **15,645** three-field reports were rewritten to four fields; only line 2 changed, byte for byte
everywhere else:

| folders | reports | before | after |
|---|---|---|---|
| `*/PT-SSP-USPrC` and `*/Modelo-gurobi-single-run`, industrial sets | 1,245 | `11;720;1440` | `11;720;1440;15840` (days x minutes per day) |
| `beezao-IPMTC-II/PT-SSP-USPrC` | 14,400 | `1;H;1440` | `0;1440;1440;H` |

Checks made: the new line matches, instance by instance, what the current binary wrote in the GA and
practitioner folders for the same instance (15,623 of 15,645; the other 22 are Gurobi reports with no
counterpart); horizon, unsupervised start and day length parse to the same values as before in all
15,645; and the spreadsheet rebuilt from scratch afterwards is identical to the previous one
(85,519 cells compared, 0 differences). The readers keep their three-field fallback for reports
outside this folder (`output/`, `AG-pre-fix-runs.tar.gz`, anything restored from git history).

### GA rerun on every instance set, 2026-10-04

All four GA folders now hold a fresh **10-run experiment with a random seed per run**
(`--GA_SEED 0`, recorded in each report) made with the fixed solver, produced on the lab machine and
consolidated from `output-rerun/`. The runs behind the published tables used to sit next to them as
`AG-genetic-algorithm-pre-fix/`; those folders were removed on 2026-11-04 and are kept compressed in
`AG-pre-fix-runs.tar.gz` (see "Old runs removed" below). The Beezao set had no published GA run, so
there was nothing to keep there.

| Folder | Reports | Validation | Best-of-10 vs the published run |
|---|---|---|---|
| `same-toolset/AG-genetic-algorithm` | 420 | 0 errors | better on 34, equal on 5, worse on 3; mean +2.5 %, max +10.2 % |
| `different-toolset/AG-genetic-algorithm` | 420 | 0 errors | better on 38, equal on 3, worse on 1; **mean +50.0 %, max +262 %** |
| `base-instances/AG-genetic-algorithm` | 370 | 0 errors | better on 9, equal on 28, worse on 0; mean +0.2 % |
| `beezao-IPMTC-II/AG-genetic-algorithm` | 14400 | 0 errors | first GA run for this set (none was published) |

Every report carries a distinct seed per run, and no run hit the GA's time cap (3600 s; the slowest
was 2328 s in the different-toolset set). Run-to-run spread: sigma 1.7 % (same), 3.1 % (different),
0.2 % (base) on average.

**The different-toolset numbers change the story told by the published table.** Those runs predate the
strong-chain fix (320 of the 420 pre-fix reports fail `reentrant-split`), so the published AG column
understates the method badly — e.g. n=1236 p=0.75 goes from 2.188 to 7.130, and n=600 p=0.75 from
1.701 to 4.857. The AG no longer stagnates on that set. **The PT runs for different toolset were not
rerun**, so the two columns are not comparable there yet: 382 of those 420 PT reports still fail
validation.

Beezao/IPMTC II, the 12 instances of the thesis table (tool switches, mean of 10 runs):

| | 931 | 932 | 933 | 946 | 947 | 948 | 952 | 953 | 954 | 958 | 959 | 960 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| HP (published) | 909 | 927 | 927 | 883 | 864 | 883 | 933 | 884 | 927 | 920 | 903 | 920 |
| AG (published) | 745 | 684 | 718 | 725 | 718 | 666 | 736 | 696 | 715 | 713 | 713 | 699 |
| AG (this rerun) | 640 | 604,5 | 606,1 | 629,9 | 646,9 | 630,2 | 613,2 | 605,2 | 620,1 | 634,3 | 637,9 | 626,8 |
| PT | 554,8 | 533,7 | 533,5 | 541,5 | 556,6 | 536,5 | 534,6 | 542,1 | 540 | 539,3 | 559,1 | 538,1 |

The new GA beats the published AG column on all 12 and loses to the PT on all 12. It also no longer
ties across the group: with 10 random seeds the values spread over 604-647, while a single fixed seed
gave the same 600 switches for all 12 (FINDINGS.md section 11 explains why the instances are so
alike).

Caveat for the time column: these ran many instances at a time, so `Tempo` is inflated by CPU
contention (n=1236: 1527 s here against 1153 s for the published solo run). The solutions are
unaffected - the GA stops on generations without improvement, not on time.

### Practitioner runs regenerated 2026-09-21

The four practitioner folders were **rerun with the fixed solver** (commit `01b7f547`) and now validate
with 0 errors. The runs that produced the published tables sat next to them as
`*-single-run-pre-fix/` until 2026-11-04, when they were removed; they are in the git history (see
"Old runs removed" below). What changed against those originals:

| Folder | Objective changed | Switches changed | Finished changed | Why |
|---|---|---|---|---|
| `same-toolset/Practitioner-single-run` | 41 of 42 | 3 | 2 | priority counter; + n=212 v7/v8 over-capacity op, n=15 p=0.75 balancing |
| `different-toolset/Practitioner-single-run` | 42 of 42 | 41 | 33 | priority counter + strong chain + op 1's time no longer spent twice |
| `base-instances/Practitioner-single-run` | 37 of 37 | 0 | 0 | priority counter only |
| `beezao-IPMTC-II/HP-practitioner-single-run` | 1440 of 1440 | 0 | 0 | priority counter only: with the horizon restored to delta* (`58e28b7c`, see FINDINGS.md section 9) every report reproduces the published switches and finished count exactly (instance 931: 196 of 200, 909 switches) |

Only the different-toolset PT (382 of 420 reports) and Modelo (4) folders still hold runs made before
the fixes, so `validateRuns.py output-final` now reports **386 errors**. It used to report 2.266: the
other 1.880 came from the `-pre-fix` folders, which no longer exist. Rerunning the different-toolset
PT is the remaining step.

### Old runs removed, 2026-11-04

The seven `-pre-fix` folders (2.771 reports, 153 MB) were deleted. They held the runs that produced
the published tables, kept until then as a record. How to get each one back:

| Folder | Reports | Where it is now |
|---|---|---|
| `same-toolset/AG-genetic-algorithm-pre-fix` | 420 | `AG-pre-fix-runs.tar.gz` (never was in git) |
| `different-toolset/AG-genetic-algorithm-pre-fix` | 420 | `AG-pre-fix-runs.tar.gz` (never was in git) |
| `base-instances/AG-genetic-algorithm-pre-fix` | 370 | `AG-pre-fix-runs.tar.gz` (never was in git) |
| `beezao-IPMTC-II/HP-practitioner-single-run-pre-fix` | 1440 | git history, commit `ed7c17be` |
| `same-toolset/Practitioner-single-run-pre-fix` | 42 | git history, commit `ed7c17be` |
| `different-toolset/Practitioner-single-run-pre-fix` | 42 | git history, commit `ed7c17be` |
| `base-instances/Practitioner-single-run-pre-fix` | 37 | git history, commit `ed7c17be` |

```bash
tar -xzf output-final/AG-pre-fix-runs.tar.gz          # extracts into output-final/, original paths
git checkout ed7c17be -- output-final/same-toolset/Practitioner-single-run-pre-fix
```

`AG-pre-fix-runs.tar.gz` is 12 MB and is **not** tracked by git: it is the only copy of those 1.210
reports, so back it up before any `git clean`.

- `python3 scripts/results/validateRuns.py output-final` checks every report against its instance.
  Findings, all traced to the code. **All are fixed in `src/` since September 2026; the GA, PT and
  Modelo runs here predate the fixes**, so they still show them. Different-toolset and practitioner
  results change with the fixed code. The same-toolset and base GA results also differ on the large
  instances (n >= 209), but for another reason: those runs come from a code version older than the
  repository's recent history, so even the original seed no longer reproduces them (FINDINGS.md
  section 12). Only the three n=212 instances with an over-capacity operation (v6, v7, v8) change
  because of a fix:
  - **Practitioner, every folder**: `src/practitioner.cpp` prints the number of *finished* priority
    operations as `unfineshedPriorityCount` and uses it in `finalSolution`, so the Practitioner
    "prioritárias não finalizadas" / "Resultado" (and Beezao HP "FO Dang") are wrong in the sheet.
    Tool switches and finished counts are right.
  - **Different toolset, PT and GA**: `splitSolutionIntoMachines` splits the sequence by operation
    count and can cut a reentrant pair at a machine boundary (≤ 1 pair per boundary): op 1 opens the
    next machine, sometimes finished while op 0 is not. Strong chain broken in 320/420 GA and 382/420
    PT reports; the op 1 counted without its op 0 inflates those objectives by a median 2.1%.
  - **Different toolset, every method**: `groupJobs` (src/loadData.cpp) adds op 1's time to op 0
    without grouping them, so op 1's time is spent twice (idle time, not infeasible).
  - **Different toolset, Practitioner**: no strong chain at all. **Modelo**: constraint (9) is a plain
    time precedence (weak chain), so split or interleaved pairs appear in all 4 of its reports.
  - **Same toolset n=212 v6/v7/v8**: one operation needs 105 tools, capacity 80. PT/GA never finish
    it; the Practitioner processes it with 80 tools in v7 and v8.
  - Harmless: grouped pairs printed with op0/op1 durations swapped; Modelo times truncated to int
    (1-minute "overlaps"); Modelo allows a switch exactly at minute 720; a `1z` cell in
    `n=75,p=0.24` (read as 1, like `std::stoi`).
  - Base instances, same-toolset PT/GA, Beezao PT: no errors.

## Map: table column -> folder

| Table | Column | Folder here | Copied from |
|---|---|---|---|
| same toolset (`table:comparativasame`) | AG | `same-toolset/AG-genetic-algorithm/` | `output/GATestes/*/MyInstancesSameToolSets` |
| same toolset | PT-SSP-USPrC | `same-toolset/PT-SSP-USPrC/` | `output/sameTesla/*` |
| different toolset (`table:comparativadiff`) | AG | `different-toolset/AG-genetic-algorithm/` | `output/GATestes/*/MyInstancesDiferentToolSets` |
| different toolset | PT-SSP-USPrC | `different-toolset/PT-SSP-USPrC/` | `output/diffTesla/*` |
| Beezao IPMTC-II (`table:resultadosbeezao`) | HP | `beezao-IPMTC-II/HP-practitioner-single-run/` | `output/BeezaoPractitioner` |
| Beezao IPMTC-II | PT-SSP-USPrC | `beezao-IPMTC-II/PT-SSP-USPrC/` | `output/BeezaoPTLarge` |
| Beezao IPMTC-II | AG (novo, 2026-10-04) | `beezao-IPMTC-II/AG-genetic-algorithm/` | `output-rerun/ipmtc-ga` |
| sheet "Same Toolset" | Practitioner, MODELO | `same-toolset/{Practitioner,Modelo-gurobi}-single-run/` | `output/{practitioner,modelo}Final/MyInstancesSameToolSets` |
| sheet "Different Toolset" | Practitioner, MODELO | `different-toolset/{Practitioner,Modelo-gurobi}-single-run/` | `output/{practitioner,modelo}Final/MyInstancesDiferentToolSets` |

## How each table value is derived from these runs

- **AG, S**: `Final Solution`. Desde 2026-10-04 os quatro conjuntos usam 10 execuções com semente
  aleatória, então S é uma distribuição: o bloco AG da planilha traz **`Melhor solução S*` = melhor
  das 10** e **`Médio da solução S` = média**. Para comparar com o PT (cuja coluna é o melhor das 10),
  use S*. Os runs publicados usavam a semente fixa 42 e estão em `AG-pre-fix-runs.tar.gz`.
- **AG, T**: mean `Time` over the 10 runs, in seconds (`scripts/results/meanTimes.sh <folder>`).
- **PT-SSP-USPrC, S** (same/different toolset): the **best (max) `Final Solution` over the 10 runs**.
- **PT-SSP-USPrC, T**: mean `Time` over the 10 runs.
- **Beezao**: the table's S is the number of **tool switches** (`switchs:` for HP; the "Trocas"
  column of `results_mean.csv` for PT), not `Final Solution`. The table uses instances
  931, 932, 933, 946–948, 952–954, 958–960; these folders hold all 1440 IPMTC-II instances.
  HP is a single run. The Beezao PT runs are 10 runs averaged in `results_mean.csv`.

## Verified against the LaTeX

- same/different AG: 42/42 rows each, S and T.
- same/different PT: spot-checked S (best of 10) and T (mean of 10) on n=15 and n=1236 rows; all exact.
- Beezao HP and PT: instance 931 checked exactly (909 and 554,8); the HP/PT columns' instance set is IPMTC-II ("Large").

## Not included on purpose

- **Beezao AG**: no run reproducing the *published* AG column exists — that column varies within each
  group of three instances, which our objective cannot do (the three share one tool matrix and differ
  only in switching time, which the SSP-USPrC objective ignores; FINDINGS.md section 11). Since
  2026-10-04 the set does have its own 10-run GA experiment
  (`beezao-IPMTC-II/AG-genetic-algorithm/`, 14400 reports, 0 errors), which beats the published AG
  column on all 12 table instances and loses to the PT on all 12.
- The unrelated runs in `output/` (GATeste1, GATestes-2 [same values as GATestes on the rows checked], TCC*, Beezao
  PT small/IPMTC-I, etc.) were not part of these tables.

## Base cases (`base-instances/`) — 2M1, 6M1, 6M2, all with p = 0.5

Source: commit `c4ebd30f` on `master` (these runs were never on the `rework` branch).
Instances are `input/BaseInstances/{2M1,6M1,6M2}/`, `r` = 0.5 / 0.6 / 0.4 respectively.
Validated cell-by-cell against `Resultados SSP-USPrC - Dang reproduzidas.csv`
(1079 cells, 0 mismatches).

| Sheet block | Folder | Runs |
|---|---|---|
| PT | `base-instances/PT-SSP-USPrC/` | 10 (`run-01`…`run-10`), 37 instances each |
| GA | `base-instances/AG-genetic-algorithm/` | 10, 37 instances each |
| Practitioner | `base-instances/Practitioner-single-run/` | 1 run, 37 instances |
| MODELO | `base-instances/Modelo-gurobi-single-run/` | 1 run (`.csv` report, `.sol`, `.txt`) |

`*_analise.csv` next to them are the pre-computed summaries from `master`.

How the sheet columns come from the runs:
- Finished / priority-unfinished / total-unfinished tasks, switch instances, tool switches:
  **mean over the 10 runs** (PT, GA); single value for Practitioner and Modelo.
- PT `Melhor solução S*` = max `Final Solution` over the 10 runs; `Médio da solução S` = mean.
- PT `Desvio Padrão σ` = std-dev of the 10 `Final Solution`s as a **% of their mean**.
- PT `Media das Melhores Soluções iniciais` = mean of `Best Initial`;
  `gap entre S0 e S*` = (S* − S0)/S* × 100.
- PT `Convergência %` = mean(`PTL`) / **500** × 100: these runs used `--PTL 500` (the largest PTL in
  their reports is 499; the sheet's INFO note says 600). `latexTables.py table-pt` defaults
  `--total-ptl` to 600; pass `--total-ptl 500` to reproduce the base-case sheet.
- GA `Melhor solução S*` / `Médio da solução S` = max / mean `Final Solution` (these runs used seed 42,
  so the 10 are identical and S* = S); `Tempo` = mean seconds.
- Modelo `Best Bound` / `Resultado` / `Tempo` come from the `.csv` report; only instances the
  solver finished have one (2M1 up to n=50, 6M1 up to n=50, 6M2 up to n=80).
