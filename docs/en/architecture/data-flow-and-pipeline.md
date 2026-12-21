# Data Flow and Pipeline

**Language:** English | [Українська](../../uk/architecture/data-flow-and-pipeline.md)

---

## 1. Introduction

Because `tkc` does not yet ship an executable driver, understanding how subsystems connect requires tracing the exact input and output C++ types at each boundary.

## 2. Purpose and Responsibilities

This page specifies:

1. Which chains of calls are currently type-compatible end-to-end.
2. Which umbrella headers exist under `include/`.
3. Where hard integration breaks prevent a complete compilation pipeline.

## 3. Architecture

### 3.1 Currently Connectable Sub-Pipelines

Two independent sub-pipelines exist in the repository:

```mermaid
flowchart LR
    subgraph P1["Sub-pipeline 1: Frontend + Semantic (AST)"]
        direction LR
        PATH["std::filesystem::path"] --> SL["SourceLoader::load()"]
        SL --> TOK["std::vector&lt;token&gt; (trailing eof)"]
        TOK --> PAR["parser::mainparse()"]
        PAR --> PROG["program (AST)"]
        PROG --> SEM["analyzer::mainanalyzer()"]
        SEM --> BOOL["bool (errors -> std::cerr)"]
    end

    subgraph P2["Sub-pipeline 2: IR + SAIR (CFG / Dataflow / UAF)"]
        direction LR
        MOD["IRModule"] --> IRB["IRBuilder"]
        IRB --> FN["IRFunction"]
        FN --> CFGB["cfgBuild::build()"]
        CFGB --> CFG["cfg::control_flow_graph"]
        CFG --> SOL["DataFlowSolver::solve()"]
        SOL --> MS["per-block MemoryState"]
        MS --> UAF["analyzeUAF"]
        UAF --> URES["UAFResult"]
    end

    P1 -. "GAP: No AST→IR Lowering" .-> P2
```

## 4. Internal Implementation

### 4.1 Stage-by-Stage Data Contracts

| Stage | Entry point | Input | Output | Error mechanism |
|---|---|---|---|---|
| File I/O | `file::readFile(const std::string&)` | File path (`.tk` / `.tkl`) | `std::string` (raw bytes) | Throws `std::runtime_error` |
| Source loading | `SourceLoader::load(const Path&)` | Entry `std::filesystem::path` | `std::vector<token>` with single trailing `tokenType::eof` | Throws `std::runtime_error` |
| Tokenization | `lexer::mainlexer(const std::string&)` | Source text | `std::vector<token>` with trailing `tokenType::eof` | Emits `tokenType::invalid` tokens |
| Parsing | `parser::mainparse()` | Non-owning `std::vector<token>*` ending in `eof` | `program` (`std::vector<stmtptr>`) | Throws `std::invalid_argument` / `std::runtime_error` |
| Semantic validation | `analyzer::mainanalyzer(const program&)` | `const program&` | `bool` | Writes to `std::cerr` and increments `errorCount` |
| IR construction | `IRBuilder` methods | `IRModule&` + typed `IRValue`s | Mutates `IRModule` in place | Throws `std::invalid_argument`, `std::logic_error`, `std::runtime_error`, `std::out_of_range`, `std::overflow_error`, `std::length_error` |
| IR verification | `IRBuilder::verifyModule()` | Bound `IRModule` | `bool` | Returns `false` on first violation |
| CFG construction | `cfgBuild::build(const IRFunction*)` | Non-owning `const IRFunction*` | `cfg::control_flow_graph` | Throws `std::invalid_argument`, `std::logic_error`, `std::out_of_range`, `std::overflow_error` |
| Dataflow solving | `DataFlowSolver::solve(graph, initialState)` | Mutable CFG + initial `MemoryState` | Populates `graph.analysis.blocks[id].{in,out}` | Throws `std::logic_error`, `std::out_of_range` |
| UAF inspection | `analyzeUAF` methods | `VariableId` / `IRInstruction` + `MemoryState` | `bool`, `std::optional<AllocationId>`, `UAFResult`, `std::vector<UAFResult>` | Returns `UAFResult::UNKNOWN` or `false` |

### 4.2 Identifier Bridging Gap in SAIR

`DataFlowSolver` and `dataflowAnalysis::transferInstruction` use `IRValue::id` (`uint64_t`) directly as `VariableId` (`uint64_t`) inside `MemoryState::pointers`, and `ALLOC` records `allocation.owner = instruction.result->id`. Because there is no IR lowering pass, no component currently defines whether pointer SSA values, memory slots, or source variables share the same `VariableId` namespace, and `STORE` / `LOAD` do **not** model heap/stack memory contents (see [Dataflow and Solver](../safetifier/sair/dataflow-and-solver.md)).

## 5. Public API and Interfaces

Umbrella headers under `include/`:

| Header | Included internal headers |
|---|---|
| `include/lexer.hxx` | `compiler/tkc_frontend/lexer/lexer.hxx`, `tokens.hxx` |
| `include/semantic.hxx` | `analyzer/analyzer.hxx`, `type/type.hxx`, `symboltable/smbtable.hxx`, `symbol/symbol.hxx` |
| `include/ir.hxx` | `compiler/tkc_ir_middleend/ir/ir.hxx`, `ir_methods.hxx` |
| `include/sair.hxx` | `cfg/engine/cfg.hxx`, `cfg/engine/edge.hxx`, `cfg/analysis/cfg.h`, `cfg/analysis/dataflow/solver/solver.hxx`, `analyses/uaf/uaf_methods.h`, `analyses/uaf/uaf_state.h` |

Notice that `include/*.hxx` paths are relative to the repository root, whereas internal `#include` directives inside `compiler/` assume subdirectories listed in `tkc_includes` (see [Build System](../development/build-system.md)).

## 6. Examples and Usage Scenarios

A conceptual call sequence matching the verified signatures:

```cpp
// Sub-pipeline 1 (note: blocked by link/compile defects noted in verified-issues.md)
SourceLoader loader;
std::vector<token> tokens = loader.load("main.tk");
parser p(&tokens);
program ast = p.mainparse();
analyzer sem;
bool ok = sem.mainanalyzer(ast);

// Sub-pipeline 2 (note: blocked by CMake/include/worklist/verifyBlock defects)
IRModule mod;
IRBuilder builder(mod);
IRFunction* fn = builder.createFunction("main");
fn->returnType = IRType::I32;
IRValue size = builder.emitconst(int64_t{8}, IRType::I64);
IRValue ptr  = builder.emitAlloc(size);
builder.emitFree(ptr);
builder.emitReturn(builder.emitconst(int32_t{0}, IRType::I32));

cfgBuild cfgBuilder;
cfg::control_flow_graph graph = cfgBuilder.build(fn);
DataFlowSolver solver;
solver.solve(graph, MemoryState{});
```

## 7. Limitations

- **No unified `Result` or error bus:** Each subsystem throws exceptions, prints to `std::cerr`, or returns `bool`/`UNKNOWN` independently.
- **No `AST → IR` bridge:** `program` cannot be lowered to `IRModule`.
- **No `UAFDiagnostic` producer:** `UAFDiagnostic` and `FreeInfo` are defined in `uaf_state.h` but never constructed anywhere.
- **No driver or CLI:** No `main()` exists outside `tests/`.

---

**Related:** [Architectural Overview](overview.md) · [SourceLoader](../frontend/source-loader.md) · [IRBuilder](../intermediate-representation/ir-builder.md) · [SAIR Index](../safetifier/sair/index.md) · [Verified Issues](../development/verified-issues.md)
