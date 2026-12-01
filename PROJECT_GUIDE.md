# Mini Spreadsheet — Team Project Guide

A small spreadsheet app written in **C17** with a **raylib + raygui** GUI.
Cells, formulas like `=SUM(A1:A5)`, CSV load/save, and bar/line charts.

- **Team:** 3 people, ~1/3 of the work each
- **Timeline:** 4 weeks
- **Platforms:** Linux Mint (gcc) and Windows (MSYS2 UCRT64 gcc)
- **Build system:** CMake + Ninja, raylib/raygui downloaded automatically (FetchContent)
- **Workflow:** GitHub organization, protected `main`, issue → branch → PR → 1 review → merge
- **CI:** GitHub Actions builds and tests on Ubuntu and Windows (MSYS2) for every PR

> Items marked **[OPEN]** are not decided yet; the recommendation is written next to them.

---

## 1. What v1 does (scope)

**Must have (v1.0):**
- Fixed grid of **26 columns (A–Z) × 100 rows**
- Click a cell to select it, arrow keys to move, type to edit, Enter to confirm
- A **formula bar** showing the raw content of the selected cell
- Cell contents: number, text, or formula starting with `=`
- Formulas: `+ - * / ^`, parentheses, unary minus, cell refs (`B3`), ranges (`A1:A10`)
- Functions: `SUM`, `AVG`, `MIN`, `MAX`, `COUNT`
- Automatic recalculation when a cell changes
- Error values: `#PARSE!`, `#DIV/0!`, `#REF!`, `#CYCLE!`, `#VALUE!`
- **Open / Save as CSV** (formulas saved as text, e.g. `=A1+B1`)
- **Bar chart and line chart** of a selected range

**Stretch goals (only after v1.0 works):**
undo/redo, copy/paste, column resize, relative references when copying formulas,
number formatting, larger/dynamic grid.

**Future functions (planned now, built after v1.0):**

| Group | Functions | Needs text values? |
|---|---|---|
| Math | `ABS`, `ROUND`, `SQRT`, `POWER`, `MOD` | No |
| Logic | `IF`, `AND`, `OR`, `NOT` | No (needs comparison operators `< > <= >= = <>`) |
| Conditional | `COUNTIF`, `SUMIF`, `AVERAGEIF` | Yes (criteria like `">10"`) |
| Lookup | `MATCH`, `INDEX`, `VLOOKUP`, `HLOOKUP` | Only when looking up or returning text |
| Text | `LEN`, `UPPER`, `LOWER`, `CONCAT` | Yes |

v1 is built so these can be added **without rewriting the parser** — see the function
table in section 3.

---

## 2. Work split (one module per person)

| | Person A — **Core & Storage** | Person B — **Formula Engine** | Person C — **GUI & Charts** |
|---|---|---|---|
| Owns | `sheet.c/h`, `csv.c/h` | `formula.c/h` | `ui.c/h`, `chart.c/h`, `main.c` |
| Builds | Cell storage, set/get cell, cell-reference parsing (`"B3"` → row 2, col 1), CSV read/write (quoted fields, commas inside quotes), test setup (CTest) | Tokenizer → recursive-descent parser → evaluator, ranges, functions, recalculation, cycle detection, error values | Grid drawing, scrolling, selection, editing, formula bar, menu (New/Open/Save), bar + line charts |
| Tested by | `tests/test_sheet.c`, `tests/test_csv.c` | `tests/test_formula.c` (e.g. `"=2+3*4"` → 14) | Manual test checklist + screenshots in README |
| Hardest part | CSV edge cases | The parser | Text editing + scrolling |

**Split confirmed by the team.** Give Person B (formula engine) to whoever is strongest in C —
the parser is the hardest part. Persons A and C should agree on `csv.h` early, because C's
Open/Save menu calls A's CSV functions.

---

## 3. Shared headers — agree on these in Week 1

These are the "contracts" between modules. Once agreed, each person can work alone.
Change them only through a PR that all three approve.

```c
/* src/sheet.h — owned by Person A */
#ifndef SHEET_H
#define SHEET_H
#include <stdbool.h>

#define SHEET_COLS 26
#define SHEET_ROWS 100

typedef enum { CELL_EMPTY, CELL_NUMBER, CELL_TEXT, CELL_FORMULA } CellType;

typedef enum {
    CELL_OK, CELL_ERR_PARSE, CELL_ERR_DIV0, CELL_ERR_REF,
    CELL_ERR_CYCLE, CELL_ERR_VALUE
} CellError;

typedef struct {
    char     *raw;    /* exactly what the user typed, e.g. "=A1+2" (NULL if empty) */
    CellType  type;
    double    value;  /* number, or result of the formula */
    CellError error;  /* CELL_OK unless the formula failed */
} Cell;

typedef struct {
    Cell cells[SHEET_ROWS][SHEET_COLS];
} Sheet;

void        sheet_init(Sheet *s);
void        sheet_free(Sheet *s);
bool        sheet_set(Sheet *s, int row, int col, const char *raw); /* copies raw */
const Cell *sheet_get(const Sheet *s, int row, int col);            /* NULL if out of range */
void        sheet_display(const Sheet *s, int row, int col, char *buf, int bufsize);
bool        cellref_parse(const char *text, int *row, int *col);    /* "B3" -> 2,1 */
void        cellref_format(int row, int col, char *buf, int bufsize); /* 2,1 -> "B3" */

#endif
```

```c
/* src/csv.h — owned by Person A */
#ifndef CSV_H
#define CSV_H
#include <stdbool.h>
#include "sheet.h"
bool csv_load(Sheet *s, const char *path);
bool csv_save(const Sheet *s, const char *path);
#endif
```

```c
/* src/formula.h — owned by Person B */
#ifndef FORMULA_H
#define FORMULA_H
#include "sheet.h"

typedef struct { double value; CellError error; } FormulaResult;

/* expr is the text after '=' , e.g. "SUM(A1:A3)*2" */
FormulaResult formula_eval(Sheet *s, const char *expr);

/* Recompute every formula cell (simple and safe for a 26x100 grid).
   Uses evaluate-on-demand (section 12), so the order cells are visited in
   does not matter. */
void formula_recalc_all(Sheet *s);
#endif
```

**Function table (inside `formula.c`) — how new functions get added later.**
The parser never contains `if (strcmp(name, "SUM") == 0) ...` chains. Instead every
function is one row in a table, so adding `VLOOKUP` later means writing one C function
and adding one line. The parser looks names up in this table (see "Function names" in
section 12):

```c
/* formula.c — owned by Person B */
typedef struct {
    Sheet *sheet;
    int    argc;
    FormulaResult args[8];          /* already-evaluated plain arguments   */
    int    r1, c1, r2, c2;          /* the range argument, if the function takes one */
    bool   has_range;
} FuncCall;

typedef FormulaResult (*FuncImpl)(const FuncCall *call);

typedef struct {
    const char *name;               /* upper-case, e.g. "SUM"            */
    int         min_args, max_args;
    FuncImpl    impl;
} FuncDef;

static FormulaResult fn_sum(const FuncCall *call);
static FormulaResult fn_avg(const FuncCall *call);
/* ... */

static const FuncDef FUNCTIONS[] = {
    { "SUM",   1, 1, fn_sum   },
    { "AVG",   1, 1, fn_avg   },
    { "MIN",   1, 1, fn_min   },
    { "MAX",   1, 1, fn_max   },
    { "COUNT", 1, 1, fn_count },
    /* future: { "IF", 3, 3, fn_if }, { "VLOOKUP", 3, 4, fn_vlookup }, ... */
};
```

**Text values (needed later for text lookups, `COUNTIF`, text functions).**
v1 results are numbers only. When the team starts on text-returning functions, extend the
shared types in one PR that all three approve:

```c
/* v2 change — do NOT do this in v1 */
typedef enum { VAL_NUMBER, VAL_TEXT } ValueKind;
typedef struct { ValueKind kind; double number; const char *text; CellError error; } FormulaResult;
```

Number-only lookups (e.g. `MATCH(5, A1:A10)` or `VLOOKUP` over a numeric table) work in v1
types already, so they can be the first lookup functions added.

```c
/* src/ui.h and src/chart.h — owned by Person C */
void ui_run(Sheet *s);   /* opens the window, runs until closed */

typedef enum { CHART_BAR, CHART_LINE } ChartType;
void chart_draw(const Sheet *s, int r1, int c1, int r2, int c2,
                ChartType type, Rectangle area);
```

---

## 4. Folder layout

```
mini-spreadsheet/
├── CMakeLists.txt
├── README.md                 # public front page (screenshots, build steps)
├── PROJECT_GUIDE.md          # this file
├── .clang-format
├── .gitignore
├── .gitattributes
├── .github/
│   ├── CODEOWNERS            # auto-assigns reviewers per module
│   └── workflows/build.yml
├── src/
│   ├── main.c                # C
│   ├── sheet.c  sheet.h      # A
│   ├── csv.c    csv.h        # A
│   ├── formula.c formula.h   # B
│   ├── ui.c     ui.h         # C
│   └── chart.c  chart.h      # C
├── tests/
│   ├── test_sheet.c          # A
│   ├── test_csv.c            # A
│   └── test_formula.c        # B
└── examples/
    └── budget.csv            # sample file for demos
```

---

## 5. One-time setup on each computer

### Linux Mint

```bash
sudo apt update
sudo apt install build-essential git cmake ninja-build \
  libasound2-dev libx11-dev libxrandr-dev libxi-dev libxcursor-dev \
  libxinerama-dev libgl1-mesa-dev libglu1-mesa-dev \
  libwayland-dev libxkbcommon-dev
```

### Windows (MSYS2)

1. Install MSYS2 from https://www.msys2.org (default path `C:\msys64`).
2. Open the **"MSYS2 UCRT64"** terminal (not "MSYS2 MSYS"). Always use this one.
3. Run:

```bash
pacman -Syu
```

(The terminal may close; reopen **UCRT64** and run it again.)

```bash
pacman -S --needed git mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-gdb
```

4. Check everything works:

```bash
gcc --version && cmake --version && ninja --version && git --version
```

### Git identity (everyone, once)

```bash
git config --global user.name "Your Name"
git config --global user.email "you@example.com"
git config --global init.defaultBranch main
git config --global pull.rebase true
```

---

## 6. Build and run (same commands on Linux and MSYS2)

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
./build/mini_spreadsheet
```

The first configure downloads raylib and raygui (needs internet, takes ~1 minute).
On Windows the program is `./build/mini_spreadsheet.exe`.

### CMakeLists.txt (starter)

```cmake
cmake_minimum_required(VERSION 3.20)
project(mini_spreadsheet C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

include(FetchContent)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES    OFF CACHE BOOL "" FORCE)

FetchContent_Declare(raylib
  GIT_REPOSITORY https://github.com/raysan5/raylib.git
  GIT_TAG 5.5
  GIT_SHALLOW TRUE)
FetchContent_Declare(raygui
  GIT_REPOSITORY https://github.com/raysan5/raygui.git
  GIT_TAG 4.0
  GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(raylib raygui)

# Core logic as a library, so tests can use it without the GUI
add_library(core src/sheet.c src/csv.c src/formula.c)
target_include_directories(core PUBLIC src)
target_compile_options(core PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(core PUBLIC m)

add_executable(mini_spreadsheet src/main.c src/ui.c src/chart.c)
target_include_directories(mini_spreadsheet PRIVATE ${raygui_SOURCE_DIR}/src)
target_compile_options(mini_spreadsheet PRIVATE -Wall -Wextra)
target_link_libraries(mini_spreadsheet PRIVATE core raylib)

enable_testing()
foreach(t sheet csv formula)
  add_executable(test_${t} tests/test_${t}.c)
  target_link_libraries(test_${t} PRIVATE core)
  add_test(NAME ${t} COMMAND test_${t})
endforeach()
```

**raygui note:** exactly one `.c` file (put it in `ui.c`) must contain:

```c
#define RAYGUI_IMPLEMENTATION
#include "raygui.h"
```

All other files just `#include "raygui.h"`.

### Tests without a framework

```c
/* tests/test_formula.c */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "formula.h"

static void expect(Sheet *s, const char *expr, double want) {
    FormulaResult r = formula_eval(s, expr);
    if (r.error != CELL_OK || fabs(r.value - want) > 1e-9) {
        printf("FAIL: %s -> %g (err %d), wanted %g\n", expr, r.value, r.error, want);
        assert(0);
    }
}

int main(void) {
    static Sheet s;
    sheet_init(&s);
    expect(&s, "2+3*4", 14);
    expect(&s, "(2+3)*4", 20);
    sheet_set(&s, 0, 0, "10");           /* A1 = 10 */
    expect(&s, "A1*2", 20);
    sheet_free(&s);
    puts("test_formula: all passed");
    return 0;
}
```

---

## 7. Repo files that prevent cross-platform pain

**.gitattributes** — stops Windows/Linux line-ending fights:

```
* text=auto eol=lf
*.png binary
```

**.gitignore**

```
build/
*.exe
*.o
.vscode/
graphify-out/
```

**.clang-format** (everyone formats before committing: `clang-format -i src/*.c src/*.h`)

```yaml
BasedOnStyle: LLVM
IndentWidth: 4
ColumnLimit: 100
```

Install clang-format: Linux `sudo apt install clang-format`, MSYS2 `pacman -S mingw-w64-ucrt-x86_64-clang-tools-extra`.

---

## 8. Code rules

- **C17**, compiled with `-Wall -Wextra`; **zero warnings** before opening a PR.
- `snake_case` names with the module prefix: `sheet_set()`, `csv_load()`, `formula_eval()`, `ui_run()`, `chart_draw()`.
- Every `malloc` has a matching `free`; check `malloc` return values.
- No global variables except inside `ui.c` (GUI state).
- Use only standard C + raylib/raygui. No POSIX-only or Windows-only calls
  (so no `strdup`, `getline`, `<unistd.h>`, `<windows.h>`) — write a small helper instead.
- Small functions, comment the *why*, not the *what*.

---

## 9. Git & GitHub workflow

### Words you'll see

| Word | Meaning |
|---|---|
| **Organization (org)** | A shared GitHub "account" that owns the repo instead of one person. Free. |
| **Owner / Member** | Org roles. Owners manage settings; members just work in repos. |
| **Remote / `origin`** | The copy of the repo on GitHub. Your laptop has a local copy. |
| **Branch** | Your own line of work, e.g. `feat/csv-load`. `main` is the shared, always-working one. |
| **Pull Request (PR)** | "Please merge my branch into `main`" — where teammates review your code. |
| **Issue** | A task or bug. Each PR closes one issue. |
| **CODEOWNERS** | A file that auto-requests the right reviewer for each file. |

### Step 1 — Everyone: make GitHub login work from the terminal

GitHub no longer accepts your password for `git push`. Easiest fix: the GitHub CLI.

Linux Mint:

```bash
sudo apt install gh
```

MSYS2 UCRT64:

```bash
pacman -S mingw-w64-ucrt-x86_64-github-cli
```

Then (both):

```bash
gh auth login
```

Choose: GitHub.com → HTTPS → "Login with a web browser". Afterwards `git push` just works.
Turn on **two-factor authentication** in GitHub settings too (orgs often require it).

### Step 2 — One person (the "owner"): create the org and invite the team

1. github.com → your avatar → **Your organizations** → **New organization** → **Free**.
2. Pick an org name (e.g. `<team-name>-dev`), contact email, "My personal account".
3. On the "Add members" page, invite the other two by username (or later: org page →
   **People** → **Invite member**). They accept from email or github.com/notifications.
4. Make **all three of you Owners** (People → ⋯ next to a name → Change role → Owner)
   so nobody is blocked if one person is away.
5. Optional: org → **Teams** → New team `core-devs` with all three; useful for giving
   the whole team access at once and for `@<org>/core-devs` mentions.

### Step 3 — Owner: create an EMPTY repo and push the local folder

1. Org page → **Repositories** → **New repository**.
   - Name: `mini-spreadsheet`, **Public** (branch protection is free only on public repos).
   - **Do not** tick "Add README", ".gitignore" or "license" — the repo must be empty,
     otherwise your first push is rejected.
2. On your computer, inside the project folder, **first create `.gitignore` and
   `.gitattributes`** from section 7 (so `build/` and `graphify-out/` never get committed), then:

```bash
git init
```

```bash
git add .
git commit -m "chore: initial project guide"
git branch -M main
```

```bash
git remote add origin https://github.com/<org>/mini-spreadsheet.git
git push -u origin main
```

3. Add a license on GitHub: **Add file → Create new file**, name it `LICENSE`, click
   **Choose a license template → MIT**, commit to `main`.
4. Repo **Settings → General → Pull Requests**: tick only **Allow squash merging**,
   and tick **Automatically delete head branches**.

### Step 4 — Owner: protect `main`

Repo **Settings → Rules → Rulesets → New ruleset → New branch ruleset**:

- Name `protect-main`, Enforcement **Active**, Target branches → **Include default branch**
- Tick **Restrict deletions** and **Block force pushes**
- Tick **Require a pull request before merging** → required approvals **1**
- Tick **Require status checks to pass** → add `linux` and `windows`
  (they appear in the list after CI has run once — come back and add them)
- Leave the **Bypass list empty**, so even owners must use PRs

### Step 5 — Owner: CODEOWNERS (auto-assign reviewers by module)

Create `.github/CODEOWNERS` (replace the placeholders with real GitHub usernames):

```
# default: anyone on the team
*                      @<org>/core-devs
/src/sheet.*           @person-a-username
/src/csv.*             @person-a-username
/tests/test_sheet.c    @person-a-username
/tests/test_csv.c      @person-a-username
/src/formula.*         @person-b-username
/tests/test_formula.c  @person-b-username
/src/ui.*              @person-c-username
/src/chart.*           @person-c-username
/src/main.c            @person-c-username
```

Now a PR touching `csv.c` automatically asks Person A to review.
(If you use the `core-devs` team line, first give the team access: repo **Settings →
Collaborators and teams → Add teams → core-devs → Write**. Otherwise delete that line.)
A person can't approve their own PR, so for your own module's files the review comes from
one of the other two — that's fine, keep "require code owner review" **off** in the ruleset.

### Step 6 — Owner: issues, labels, board

1. Repo → **Issues → Labels**: add `module:core`, `module:formula`, `module:gui`,
   `bug`, `good first issue`, `week-1` … `week-4`.
2. Repo → **Issues → Milestones**: `v1.0` with the end date of week 4.
3. Org → **Projects → New project → Board**. Columns: To do / In progress / In review / Done.
   Link it to the repo (project ⋯ → Settings → Manage access / or repo → Projects → Link).
4. Create one issue per task from section 11, assign the person, add label + milestone,
   add to the board.

### Step 7 — The other two: get the code

Accept the org invite, run Step 1, then:

```bash
git clone https://github.com/<org>/mini-spreadsheet.git
cd mini-spreadsheet
```

### Daily flow (everyone)

```bash
git switch main
git pull
git switch -c feat/csv-load        # one branch per issue
```

…write code, build, run tests…

```bash
git add src/csv.c src/csv.h tests/test_csv.c
git commit -m "feat(csv): load quoted fields"
git push -u origin feat/csv-load
```

Then open a Pull Request on GitHub, write `Closes #12` in the description, ask a teammate to review.
After approval + green CI → **Squash and merge** → delete the branch.

### How to review a teammate's PR

1. Open the PR → **Files changed** tab.
2. Click the `+` next to a line to leave a comment ("this can leak memory if malloc fails").
3. Optionally test locally: `gh pr checkout 12`, build, run.
4. **Review changes** → **Approve**, or **Request changes** with a short reason.
5. Be kind and specific; ask questions instead of ordering ("could this overflow when…?").

### When Git says "conflict"

```bash
git fetch
git rebase origin/main
```

Git stops at each conflicted file. Open it, keep the right lines, delete the
`<<<<<<<`, `=======`, `>>>>>>>` markers, then:

```bash
git add src/the_file.c
git rebase --continue
```

When done, rebuild, run tests, and:

```bash
git push --force-with-lease
```

Stuck? `git rebase --abort` puts everything back the way it was. Ask a teammate.

### Rules

- Never push directly to `main`.
- Branch names: `feat/...`, `fix/...`, `test/...`, `docs/...`
- Commit messages: `feat: ...`, `fix: ...`, `test: ...`, `docs: ...`, `refactor: ...`
- Keep PRs small (under ~300 lines). Review teammates' PRs within 24 hours.
- If `main` moved while you worked: `git fetch` then `git rebase origin/main`, fix conflicts, `git push --force-with-lease`.

---

## 10. CI — `.github/workflows/build.yml`

```yaml
name: build
on:
  pull_request:
  push:
    branches: [main]

jobs:
  linux:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v4
      - name: Install dependencies
        run: |
          sudo apt-get update
          sudo apt-get install -y ninja-build libasound2-dev libx11-dev libxrandr-dev \
            libxi-dev libxcursor-dev libxinerama-dev libgl1-mesa-dev libglu1-mesa-dev \
            libwayland-dev libxkbcommon-dev
      - run: cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
      - run: cmake --build build
      - run: ctest --test-dir build --output-on-failure

  windows:
    runs-on: windows-latest
    defaults:
      run:
        shell: msys2 {0}
    steps:
      - uses: actions/checkout@v4
      - uses: msys2/setup-msys2@v2
        with:
          msystem: UCRT64
          update: true
          install: >-
            git
            mingw-w64-ucrt-x86_64-gcc
            mingw-w64-ucrt-x86_64-cmake
            mingw-w64-ucrt-x86_64-ninja
      - run: cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
      - run: cmake --build build
      - run: ctest --test-dir build --output-on-failure
```

---

## 11. Four-week plan

| Week | Goal | Person A | Person B | Person C |
|---|---|---|---|---|
| **1 — Setup** | Everyone builds the same empty app; CI green | Org, repo, ruleset, CODEOWNERS, board (section 9); `sheet.h` + `csv.h` drafts | `formula.h` draft; read about recursive-descent parsers | CMakeLists, CI file, raylib "hello window" with an empty grid |
| **2 — Basics** | Each module works alone | `sheet_set/get`, `cellref_parse`, tests | Tokenizer + numbers + `+ - * / ^ ( )`, tests | Draw grid, headers, select cell, edit text, formula bar |
| **3 — Connect** | The app is a usable spreadsheet | CSV load/save + tests; menu hooks for C | Cell refs, ranges, `SUM AVG MIN MAX COUNT`, `formula_recalc_all` | Open/Save menu, scrolling, bar chart |
| **4 — Finish** | v1.0 release | CSV edge cases, example files, memory check | Errors (`#DIV/0!`, `#REF!`), cycle detection (`#CYCLE!`) | Line chart, polish, screenshots, README |

**End of week 4:** tag the release:

```bash
git tag v1.0.0 && git push origin v1.0.0
```

### Definition of done (for any task)

- [ ] Builds on Linux and Windows CI with zero warnings
- [ ] Tests added/updated and passing (or manual checklist for GUI)
- [ ] Formatted with clang-format
- [ ] Reviewed and approved by one teammate
- [ ] Issue closed by the PR

---

## 12. How the formula engine works (for Person B, and everyone curious)

```
"=SUM(A1:A3)*2"
   │ tokenizer
   ▼
[SUM] [(] [A1] [:] [A3] [)] [*] [2]
   │ parser (recursive descent)
   ▼
expr   := term   (('+' | '-') term)*
term   := power  (('*' | '/') power)*
power  := unary  ('^' power)?
unary  := '-' unary | primary
primary:= NUMBER | CELLREF | FUNC '(' args ')' | '(' expr ')'
args   := (range | expr) (',' (range | expr))*      # FUNC looked up in the function table
   │ evaluate while parsing
   ▼
value = 2 * (A1 + A2 + A3)
```

**Function names:** when `primary` sees a name followed by `(`, it upper-cases the name and
searches the `FUNCTIONS[]` table (section 3). Not found → `#PARSE!`. Wrong number of
arguments (outside `min_args..max_args`) → `#VALUE!`. Found → collect the arguments into a
`FuncCall` and call the row's `impl`. The parser itself never knows what `SUM` means.

**Evaluate-on-demand (recalculation rule):** when the parser reaches a cell reference
such as `B1`:

- `B1` is empty → value `0`
- `B1` is a number → use its value
- `B1` is text → `#VALUE!`
- `B1` is a **formula** → **evaluate B1's formula now (recursively)** and use that result.
  Never trust B1's stored `value` here — it may be from before the latest edit.

Why: if A1 is `=B1+1` and B1 is `=5`, a simple row-by-row recalc computes A1 *before* B1 and
reads a stale B1. Evaluating on demand gives the right answer in any order, so
`formula_recalc_all()` can just loop over every cell, call the evaluator, and store each
result in the cell's `value` / `error` (the stored value is only for the GUI to display).
Ranges (`A1:A3`) follow the same rule for every cell inside them.

**Cycle detection:** keep a `static bool visiting[SHEET_ROWS][SHEET_COLS]` inside `formula.c`.
Before evaluating a referenced cell's formula, set its flag; if you reach a cell whose flag is
already set → `#CYCLE!`. Clear the flag when that cell's evaluation returns (also on errors).
This only works because of evaluate-on-demand — the recursion is what follows the chain
`A1 → B1 → A1`.

**Tests Person B must have:**

```c
sheet_set(&s, 0, 0, "=B1+1");  /* A1 */
sheet_set(&s, 0, 1, "=5");     /* B1 */
formula_recalc_all(&s);
/* A1 must be 6, even though A1 is visited before B1 */

sheet_set(&s, 0, 0, "=B1");    /* A1 -> B1 */
sheet_set(&s, 0, 1, "=A1");    /* B1 -> A1 */
formula_recalc_all(&s);
/* both cells must have error CELL_ERR_CYCLE, and the program must not crash */
```

---

## 13. Decisions

**Settled**

- Project: mini spreadsheet, C17, raylib 5.5 + raygui 4.0
- Build: CMake + Ninja + FetchContent; Linux Mint (gcc) and Windows (MSYS2 UCRT64 gcc)
- CI: GitHub Actions on Ubuntu and Windows/MSYS2 for every PR
- Work split: A = core & CSV, B = formula engine, C = GUI & charts
- Grid: fixed 26 × 100
- v1 functions: `SUM AVG MIN MAX COUNT`; future math/logic/lookup/text functions via the function table
- Git: GitHub org, public repo, protected `main`, squash-merge PRs with 1 approval
- The team does `git init` and the GitHub setup themselves (section 9)

**Still open [OPEN]**

- Org name and repo name
- Who is Person A / B / C
- Week 1 start date and a weekly 30-minute sync call
