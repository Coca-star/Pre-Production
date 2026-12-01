# Graph Report - mini-spreadsheet  (2026-11-24)

## Corpus Check
- Corpus is ~3,472 words - fits in a single context window. You may not need a graph.

## Summary
- 48 nodes · 76 edges · 6 communities
- Extraction: 83% EXTRACTED · 17% INFERRED · 0% AMBIGUOUS · INFERRED: 13 edges (avg confidence: 0.79)
- Token cost: 0 input · 0 output

## Community Hubs (Navigation)
- Core Storage & CSV (A)
- Function Table & Errors
- Build, CI & Code Rules
- Formula Parser (B)
- Team Workflow & GUI (C)
- Project Scope & Stack

## God Nodes (most connected - your core abstractions)
1. `sheet.h` - 9 edges
2. `formula_eval()` - 7 edges
3. `formula.h` - 6 edges
4. `ui_run()` - 6 edges
5. `csv.h` - 5 edges
6. `GitHub Actions CI (build.yml, linux + windows)` - 5 edges
7. `Recursive-descent Parser (expr/term/power/unary/primary grammar)` - 5 edges
8. `Mini Spreadsheet Project` - 4 edges
9. `CMake + Ninja + FetchContent Build` - 4 edges
10. `Person A - Core & Storage` - 4 edges

## Surprising Connections (you probably didn't know these)
- `Function Table (FUNCTIONS[])` --semantically_similar_to--> `Shared Header Contracts`  [INFERRED] [semantically similar]
  PROJECT_GUIDE.md → PROJECT_GUIDE.md  _Bridges community 0 → community 1_
- `formula_eval()` --implements--> `Cycle Detection (visiting flags)`  [INFERRED]
  PROJECT_GUIDE.md → PROJECT_GUIDE.md  _Bridges community 3 → community 1_
- `ui_run()` --calls--> `formula_recalc_all()`  [INFERRED]
  PROJECT_GUIDE.md → PROJECT_GUIDE.md  _Bridges community 3 → community 0_
- `ui_run()` --references--> `raygui 4.0`  [EXTRACTED]
  PROJECT_GUIDE.md → PROJECT_GUIDE.md  _Bridges community 5 → community 0_
- `CMake + Ninja + FetchContent Build` --references--> `core library target (sheet, csv, formula)`  [EXTRACTED]
  PROJECT_GUIDE.md → PROJECT_GUIDE.md  _Bridges community 5 → community 2_

## Import Cycles
- None detected.

## Hyperedges (group relationships)
- **Formula evaluation pipeline (tokenize -> parse -> function table -> result)** — project_guide_tokenizer, project_guide_recursive_descent_parser, project_guide_function_table, project_guide_formula_eval, project_guide_formularesult, project_guide_cycle_detection [EXTRACTED 1.00]
- **Three-person module ownership split** — project_guide_person_a_core_storage, project_guide_person_b_formula_engine, project_guide_person_c_gui_charts, project_guide_shared_header_contracts, project_guide_codeowners [EXTRACTED 1.00]
- **PR quality gate (ruleset, CI, review, definition of done)** — project_guide_protect_main_ruleset, project_guide_github_actions_ci, project_guide_codeowners, project_guide_definition_of_done, project_guide_github_workflow [INFERRED 0.85]

## Communities (6 total, 0 thin omitted)

### Community 0 - "Core Storage & CSV (A)"
Cohesion: 0.29
Nodes (10): Cell struct, CellType enum, csv.h, csv_load(), csv_save(), Person A - Core & Storage, Sheet struct (26x100 grid), sheet.h (+2 more)

### Community 1 - "Function Table & Errors"
Cohesion: 0.25
Nodes (7): CellError enum, Error Values (#PARSE! #DIV/0! #REF! #CYCLE! #VALUE!), FormulaResult struct, FuncCall struct, FuncDef struct, Future Functions (Math, Logic, Conditional, Lookup, Text), v2 Text Values (ValueKind)

### Community 2 - "Build, CI & Code Rules"
Cohesion: 0.22
Nodes (8): core library target (sheet, csv, formula), Cross-platform Repo Files (.gitattributes, .gitignore, .clang-format), Definition of Done, Folder Layout, Framework-less Tests (CTest + assert), GitHub Actions CI (build.yml, linux + windows), MSYS2 UCRT64 Toolchain, protect-main Ruleset

### Community 3 - "Formula Parser (B)"
Cohesion: 0.38
Nodes (6): cellref_parse(), formula_eval(), formula.h, formula_recalc_all(), sheet_get(), Tokenizer

### Community 4 - "Team Workflow & GUI (C)"
Cohesion: 0.47
Nodes (6): chart_draw() / ChartType, CODEOWNERS, Four-week Plan, GitHub Org Workflow (issue -> branch -> PR -> review -> squash merge), Person B - Formula Engine, Person C - GUI & Charts

### Community 5 - "Project Scope & Stack"
Cohesion: 0.40
Nodes (6): CMake + Ninja + FetchContent Build, Mini Spreadsheet Project, Open Decisions (org name, role assignment, start date), raygui 4.0, raylib 5.5, v1.0 Scope

## Knowledge Gaps
- **5 isolated node(s):** `v1.0 Scope`, `CellType enum`, `Folder Layout`, `Cross-platform Repo Files (.gitattributes, .gitignore, .clang-format)`, `Open Decisions (org name, role assignment, start date)`
  These have ≤1 connection - possible missing edges or undocumented components. (Counts symbols only; 6 node(s) total have ≤1 connection when file, concept and rationale nodes are included.)

## Suggested Questions
_Questions this graph is uniquely positioned to answer:_

- **Why does `Framework-less Tests (CTest + assert)` connect `Build, CI & Code Rules` to `Core Storage & CSV (A)`, `Formula Parser (B)`?**
  _High betweenness centrality (0.233) - this node is a cross-community bridge._
- **Are the 5 inferred relationships involving `formula_eval()` (e.g. with `Cycle Detection (visiting flags)` and `Recursive-descent Parser (expr/term/power/unary/primary grammar)`) actually correct?**
  _`formula_eval()` has 5 INFERRED edges - model-reasoned connections that need verification._
- **What connects `v1.0 Scope`, `CellType enum`, `Folder Layout` to the rest of the system?**
  _5 weakly-connected nodes found - possible documentation gaps or missing edges._
- **Why does `formula_eval()` connect `Formula Parser (B)` to `Function Table & Errors`, `Build, CI & Code Rules`?**
  _High betweenness centrality (0.224) - this node is a cross-community bridge._
- **Are the 2 inferred relationships involving `ui_run()` (e.g. with `formula_recalc_all()` and `sheet_set()`) actually correct?**
  _`ui_run()` has 2 INFERRED edges - model-reasoned connections that need verification._
- **Why does `sheet.h` connect `Core Storage & CSV (A)` to `Formula Parser (B)`?**
  _High betweenness centrality (0.214) - this node is a cross-community bridge._