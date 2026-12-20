# TK-Language Architecture

## 1. Overview

TK-Language is an independent programming language and compiler developed as part of the Toolchain Kit Initiative (TKI).

The compiler infrastructure (`tkc`) is implemented in C++20 and follows a modular architecture that separates source processing, semantic validation, intermediate representation, static analysis, and diagnostics.

The architecture is built around the following principles:

- **Modularity:** Each compiler subsystem has a clearly defined responsibility.
- **Separation of Concerns:** Parsing, semantic analysis, IR processing, and memory safety analysis remain independent responsibilities.
- **Representation Independence:** AST, semantic types, and IR maintain separate representations of program information.
- **Explicit Dependencies:** Components communicate through defined interfaces and dependencies.
- **Reusability:** Analysis infrastructure should be reusable by multiple compiler components.
- **Static Verification:** Program correctness and memory safety properties should be checked before execution whenever possible.
- **Extensibility:** Individual subsystems should be able to evolve without requiring unnecessary changes to the rest of the compiler.

The current implementation provides foundations for the Frontend, Semantic Analysis, IR Middleend, Safetifier, and Diagnostics.

The complete compilation pipeline and integration of all components are still under development.

---

## 2. High-Level Architecture

TK-Language is organized into five primary architectural areas:

1. Frontend
2. Static Analysis
3. IR Middleend
4. Safetifier
5. Diagnostics

Static Analysis contains Semantic Analysis, while Safetifier is a separate memory-safety analysis subsystem.

### 2.1 Compilation Architecture

```text
                 TK-Language Source
                         |
                         v
              +----------------------+
              |       Frontend       |
              |                      |
              |     SourceLoader     |
              |        Lexer         |
              |        Parser        |
              |         AST          |
              +----------------------+
                         |
                         v
              +----------------------+
              |   Semantic Analysis  |
              |                      |
              |    Type System       |
              |    Symbol Table      |
              |    Analyzer          |
              +----------------------+
                         |
                         v
              +----------------------+
              |     IR Middleend     |
              |                      |
              |      IRModule        |
              |      IRFunction      |
              |      BasicBlock      |
              |     IRInstruction    |
              |      IRBuilder       |
              +----------------------+
                         |
                         v
              +----------------------+
              |      Safetifier      |
              |                      |
              |    Memory State      |
              |        SAIR          |
              |                      |
              |    CFG Analysis      |
              |   Data Flow Analysis |
              |    Safety Analyses   |
              +----------------------+
                         |
                         v
              +----------------------+
              |    Future Backend    |
              |                      |
              |   Code Generation    |
              +----------------------+
                         |
                         v
                   Native Binary
```

**Important:** This diagram represents the intended compilation architecture. It does not imply that all stages are currently connected or that a complete executable compilation pipeline is available.

### 2.2 Component Responsibilities

| Component | Responsibility |
|---|---|
| Frontend | Source acquisition, tokenization, parsing, AST construction |
| Semantic Analysis | Validation of declarations, expressions, types, and scopes |
| IR Middleend | Intermediate representation and IR construction |
| Safetifier | Reusable infrastructure for static safety verification |
| SAIR | Analysis of IR for memory-related correctness |
| Diagnostics | Compiler diagnostic infrastructure |
| Backend | Future target-specific code generation |

### 2.3 Architectural Dependencies

The intended processing relationships are:

- Frontend produces AST representations.
- Semantic Analysis validates AST structures and their meaning.
- IR Middleend provides a representation independent of source syntax.
- Safetifier provides memory-safety analysis infrastructure.
- SAIR consumes IR-related information for memory analysis.
- Backend will consume validated IR for code generation.
- Diagnostics provides infrastructure for reporting compiler errors and other diagnostic information.

The architecture should avoid unnecessary dependencies between unrelated components.

---

## 3. Repository Structure

The repository separates compiler implementation, build configuration, documentation, tests, and project resources.

### 3.1 Root Structure

```text
TK-language/
|
+-- assets/
|
+-- cmake/
|   +-- compiler_options.cmake
|
+-- compiler/
|   |
|   +-- tkc_diagnostics/
|   |
|   +-- tkc_frontend/
|   |   |
|   |   +-- ast/
|   |   |
|   |   +-- common/
|   |   |
|   |   +-- lexer/
|   |   |
|   |   +-- parser/
|   |
|   +-- tkc_ir_middleend/
|   |   +-- ir/
|   |
|   +-- tkc_static_analysis/
|       |
|       +-- semantic/
|       |
|       +-- safetifier/
|
+-- docs/
|   |
|   +-- ast/
|   +-- frontend/
|   +-- ir/
|   +-- safetifier/
|   +-- semantic/
|
+-- include/
|   +-- ir.hxx
|   +-- sair.hxx
|
+-- tests/
|   +-- fixtures/
|   +-- test_lexer.cxx
|   +-- test_source_loader.cxx
|
+-- CMakeLists.txt
+-- ARCHITECTURE.md
+-- CONTRIBUTING.md
+-- README.md
+-- eco.toml
+-- LICENSE
```

The structure reflects the current implementation. Planned components are not represented as existing directories unless they have already been introduced.

---

## 4. Frontend

**Location:** `compiler/tkc_frontend/`

The Frontend is responsible for transforming TK-Language source files into structured representations that can be processed by subsequent compiler components.

It consists of four major areas:

1. Common Infrastructure
2. SourceLoader
3. Lexer
4. Parser and AST

### 4.1 Common Infrastructure

**Location:** `compiler/tkc_frontend/common/`

Contains shared infrastructure used by frontend components.

Current organization:

```text
common/
|
+-- file/
|   +-- file.cxx
|   +-- file.hxx
|
+-- source/
|   +-- source_loader.cxx
|   +-- source_loader.hxx
|
+-- sourcepos.hxx
```

Responsibilities:

- File-related operations.
- Source-file handling.
- Source position representation.
- Shared frontend infrastructure.

### 4.2 SourceLoader

**Location:** `compiler/tkc_frontend/common/source/`

SourceLoader manages source acquisition and dependency expansion.

Its responsibilities include:

- Reading source files.
- Processing `inc` directives.
- Resolving `use` directives.
- Loading imported modules.
- Expanding imported source files.
- Detecting circular dependencies.
- Preventing duplicate imports.
- Managing recursive inclusion.
- Enforcing include-depth restrictions.

SourceLoader uses lexical processing to prepare source files for Parser consumption.

Its implementation is separated from the Parser to keep source acquisition independent from syntactic analysis.

### 4.3 Lexer

**Location:** `compiler/tkc_frontend/lexer/`

The Lexer transforms source text into tokens.

Current structure:

```text
lexer/
|
+-- lexer.hxx
+-- tokens.hxx
|
+-- src/
    +-- lexer.cxx
```

Its responsibilities include recognizing:

- Keywords.
- Identifiers.
- Numeric literals.
- String literals.
- Character literals.
- Operators.
- Punctuation.
- Comments.
- Whitespace.

The Lexer produces token structures containing token types and lexemes.

It does not construct AST nodes or perform semantic validation.

### 4.4 Parser

**Location:** `compiler/tkc_frontend/parser/`

The Parser implements recursive descent parsing.

It consumes tokens and constructs an Abstract Syntax Tree.

Its responsibilities include:

- Function declarations.
- Variable declarations.
- Type parsing.
- Block statements.
- Conditional statements.
- Loop statements.
- Return statements.
- Expression parsing.
- Function calls.
- Assignment expressions.
- Pointer-related expressions.
- Memory allocation and deallocation expressions.

Expression parsing uses precedence-based parsing.

The Parser is responsible for syntactic correctness and AST construction, not full semantic validation.

### 4.5 Abstract Syntax Tree

**Location:** `compiler/tkc_frontend/ast/`

The AST represents the source-level syntactic structure of TK-Language programs.

Its implementation is separated into:

- `ast.hxx`
- `exprs.hxx`
- `stmts.hxx`

#### Expression Hierarchy

The expression representation includes structures such as:

- `LiteralExpr`
- `VariableExpr`
- `BinaryExpr`
- `UnaryExpr`
- `groupingExpr`
- `assignmentExpr`
- `callExpr`
- `newExpr`
- `delExpr`

#### Statement Hierarchy

The statement representation includes:

- `Blockstmt`
- `Ifstmt`
- `varDeclStmt`
- `whileStmt`
- `expressionstmt`
- `forStmt`
- `returnstmt`
- `fnstmt`

The AST also contains source-level type information.

AST ownership is implemented using C++ ownership mechanisms such as `std::unique_ptr`.

**Architectural boundary:** AST represents source syntax. It must remain conceptually independent of the IR representation.

---

## 5. Static Analysis — Semantic Analysis

**Location:** `compiler/tkc_static_analysis/semantic/`

Semantic Analysis validates the meaning of syntactically valid programs.

Its primary responsibility is to determine whether declarations, expressions, types, and scopes satisfy the language's semantic rules.

Current structure:

```text
semantic/
|
+-- analyzer/
|   +-- analyzer.cxx
|   +-- analyzer.hxx
|   +-- expressions.cxx
|   +-- statements.cxx
|   +-- variables.cxx
|
+-- symbol/
|   +-- symbol.cxx
|   +-- symbol.hxx
|
+-- symboltable/
|   +-- smb.cxx
|   +-- smbtable.hxx
|
+-- type/
    +-- type.cxx
    +-- type.hxx
```

### 5.1 Semantic Analyzer

**Location:** `semantic/analyzer/`

The Semantic Analyzer validates AST structures.

Its responsibilities include:

- Variable declaration validation.
- Function declaration validation.
- Expression validation.
- Statement validation.
- Return type checking.
- Scope-related checks.
- LValue validation.
- Type compatibility checks.
- Identifier resolution through symbol infrastructure.

The implementation separates expression, statement, and variable analysis into individual source files.

### 5.2 Type System

**Location:** `semantic/type/`

The Type System provides internal type representation and type-related operations.

Its responsibilities include:

- Type representation.
- Type comparison.
- Type compatibility.
- Pointer information.
- Reference information.
- Type validation.
- Type resolution.

Semantic types must remain independent from source syntax and target-specific machine representation.

### 5.3 Symbol

**Location:** `semantic/symbol/`

The Symbol subsystem represents information associated with declared program entities.

It provides the information required for identifier resolution and semantic validation.

### 5.4 Symbol Table

**Location:** `semantic/symboltable/`

The Symbol Table manages declaration information and symbol lookup.

Its responsibilities include:

- Symbol registration.
- Symbol lookup.
- Scope management.
- Access to declared entities.
- Nested declaration resolution.

### 5.5 Semantic Analysis Boundaries

Semantic Analysis and Safetifier have separate responsibilities.

Semantic Analysis checks whether a program follows the language's semantic rules.

Safetifier checks program behavior and memory-related safety properties.

Semantic Analysis must not become responsible for IR-level memory verification.

Likewise, Safetifier should not replace the language's semantic validation system.

---

## 6. IR Middleend

**Location:** `compiler/tkc_ir_middleend/`

The IR Middleend provides the intermediate representation infrastructure of TK-Language.

Its purpose is to represent program operations independently of their original source syntax.

Current structure:

```text
tkc_ir_middleend/
|
+-- CMakeLists.txt
|
+-- ir/
    +-- ir.hxx
    +-- ir.cxx
    +-- ir_methods.hxx
    +-- alloc_free.cxx
```

### 6.1 IR Core Structures

The current IR implementation contains the following primary structures:

- `IRModule`
- `IRFunction`
- `BasicBlock`
- `IRInstruction`
- `IRValue`
- `IRParameter`

Their relationships:

```text
IRModule
   |
   +-- IRFunction
          |
          +-- Parameters
          |
          +-- BasicBlock
                 |
                 +-- IRInstruction
                        |
                        +-- Operands
                        +-- Result
                        +-- Targets
```

#### IRModule

Represents a collection of IR functions.

#### IRFunction

Represents an individual function.

Contains:

- Function name.
- Return type.
- Parameters.
- Basic blocks.

#### BasicBlock

Represents a sequence of IR instructions.

Basic blocks are fundamental units for subsequent control-flow analysis.

#### IRInstruction

Represents an individual compiler operation.

Contains:

- Opcode.
- Optional result.
- Operands.
- Control-flow targets.
- Optional constant.
- Callee information.

#### IRValue

Represents a typed IR value identified by a numeric identifier.

### 6.2 IR Types

Current IR types:

| Type | Meaning |
|---|---|
| `VOID` | No value |
| `I8` | 8-bit integer |
| `I16` | 16-bit integer |
| `I32` | 32-bit integer |
| `I64` | 64-bit integer |
| `F32` | 32-bit floating-point |
| `F64` | 64-bit floating-point |
| `PTR` | Pointer |

IR types are separate from AST and Semantic Analysis types.

### 6.3 IR Instructions

The current instruction set includes:

| Category | Instructions |
|---|---|
| Arithmetic | `ADD`, `SUB`, `MUL`, `DIV` |
| Memory | `LOAD`, `STORE` |
| Allocation | `ALLOC`, `FREE` |
| Functions | `CALL`, `RET` |
| Control Flow | `JMP`, `BR` |
| Constants | `CONST` |

### 6.4 IRBuilder

**Location:** `ir/ir_methods.hxx`

`IRBuilder` provides infrastructure for constructing IR modules.

Its responsibilities include:

- Creating functions.
- Finding functions.
- Managing the current function.
- Creating basic blocks.
- Managing insertion points.
- Generating unique IR values.
- Emitting instructions.
- Constructing arithmetic operations.
- Constructing memory operations.
- Generating function calls.
- Generating return instructions.
- Generating control-flow instructions.
- Verifying blocks.
- Verifying functions.
- Verifying complete modules.

IRBuilder is responsible for IR construction and structural verification.

It does not replace Semantic Analysis.

### 6.5 IR as an Architectural Boundary

IR provides an intermediate representation between frontend-specific structures and subsequent compiler infrastructure.

Its main architectural purpose is to prevent later compiler components from depending directly on Parser internals.

The complete AST-to-IR lowering implementation and integration remain development tasks.

---

## 7. Safetifier

**Location:** `compiler/tkc_static_analysis/safetifier/`

Safetifier is TK-Language's static safety-analysis subsystem.

Its purpose is to provide reusable infrastructure for verifying memory-related correctness and identifying potentially unsafe program behavior.

Safetifier is designed as a modular library rather than a single monolithic analysis pass.

Its functionality should be accessible to other compiler components through well-defined interfaces.

Potential consumers include:

- IR processing infrastructure.
- Semantic Analysis.
- Other compiler components that require memory-related verification.

The analysis implementation is separated into independent subsystems.

### 7.1 Current Structure

```text
safetifier/
|
+-- CMakeLists.txt
|
+-- borrow/
|   +-- MemoryModel/
|       +-- state.h
|
+-- sair/
|   |
|   +-- CMakeLists.txt
|   |
|   +-- cfg/
|   |   |
|   |   +-- engine/
|   |   |   +-- cfg.hxx
|   |   |   +-- edge.hxx
|   |   |
|   |   +-- analysis/
|   |       +-- cfg.cpp
|   |       +-- cfg.h
|   |       |
|   |       +-- dataflow/
|   |           +-- dataflow.cxx
|   |           +-- dataflowstate.cxx
|   |           +-- transferFunctions.cxx
|   |           |
|   |           +-- solver/
|   |               +-- solver.cxx
|   |               +-- solver.hxx
|   |
|   +-- analyses/
|       |
|       +-- CMakeLists.txt
|       |
|       +-- uaf/
|           +-- uaf.cpp
|           +-- uaf_methods.h
|           +-- uaf_state.h
|
+-- state/
    |
    +-- CMakeLists.txt
    +-- memory_state.h
    +-- memory_state_merging.h
    |
    +-- src/
        +-- allocation.cxx
        +-- memory_state_merging.cpp
        +-- pointer.cpp
```

### 7.2 Safetifier Library Design

Safetifier is intended to provide reusable memory-verification functionality.

Instead of requiring every compiler component to implement its own memory checks, components should be able to use the appropriate Safetifier interfaces.

The library should expose functionality according to the type of verification being performed.

This design separates:

- Memory representation.
- Memory-state operations.
- Analysis infrastructure.
- Individual safety checks.
- Integration interfaces.

The goal is to make memory-safety verification reusable across the compiler without coupling consumers to the internal implementation of individual analyses.

The current repository contains the foundations of this architecture. Its complete public API and integration are still under development.

---

## 8. Safetifier — Memory State

**Location:** `safetifier/state/`

The State subsystem provides the memory model used by Safetifier analyses.

Its main structures are:

- `MemoryState`
- `AllocationInfo`
- `PointerInfo`
- `MemoryStateMerger`

### 8.1 Allocation Model

Every tracked allocation has an identifier and associated allocation information.

The current allocation states are:

| State | Meaning |
|---|---|
| `LIVE` | Allocation is currently alive |
| `FREED` | Allocation has been deallocated |
| `MAYBE_FREED` | Allocation may have been deallocated |
| `ESCAPED` | Allocation ownership or lifetime escaped the current analysis context |
| `UNKNOWN` | Allocation state cannot be determined |

`AllocationInfo` stores:

- Allocation identifier.
- Allocation state.
- Owner variable identifier.
- Heap allocation information.

### 8.2 Pointer Model

`PointerInfo` represents information about tracked pointers.

Its state values include:

| State | Meaning |
|---|---|
| `NULLPTR` | Null pointer |
| `VALID` | Pointer references a valid allocation |
| `DANGLING` | Pointer references invalidated memory |
| `UNKNOWN` | Pointer state is unknown |

Pointer information also includes:

- A set of possible allocation targets.
- Information about whether the pointer may be null.

### 8.3 MemoryState

`MemoryState` maintains:

- Allocation information.
- Pointer information.
- Allocation identifier generation.

Its operations include:

- Creating allocations.
- Freeing allocations.
- Setting null pointers.
- Copying pointer information.
- Binding pointers to allocations.
- Retrieving pointer states.

### 8.4 MemoryStateMerger

`MemoryStateMerger` combines memory states from different control-flow paths.

Its responsibilities include:

- Merging allocation states.
- Merging pointer states.
- Combining possible pointer targets.
- Preserving uncertainty between execution paths.

For example, if an allocation is alive on one execution path but freed on another, the resulting state must represent that uncertainty rather than incorrectly treating the allocation as definitely alive or definitely freed.

This is important for correct analysis of conditional execution.

---

## 9. SAIR — Semantic Analysis for Intermediate Representation

**Location:** `safetifier/sair/`

SAIR is the IR-analysis subsystem of Safetifier.

Its purpose is to analyze Intermediate Representation for memory-related errors and correctness violations.

SAIR works at the IR level rather than relying exclusively on source-level syntax.

This provides a representation-independent foundation for analyzing memory operations and control flow.

### 9.1 SAIR Responsibilities

SAIR is responsible for:

- Processing IR functions.
- Building control-flow information.
- Propagating memory states.
- Analyzing memory-related instructions.
- Detecting invalid memory operations.
- Providing infrastructure for additional safety analyses.

Its architecture is divided into:

1. CFG Engine.
2. CFG Analysis.
3. Data Flow Analysis.
4. Individual Analyses.

### 9.2 Control Flow Graph Engine

**Location:** `sair/cfg/engine/`

The CFG Engine defines the core graph structures.

Its current implementation includes:

- `control_flow_graph`
- `basic_block`
- `edge`
- `worklist`

A control-flow graph represents the relationships between basic blocks of an IR function.

The current edge types include:

- `NORMAL`
- `TRUE_BRANCH`
- `FALSE_BRANCH`

The CFG stores a reference to its associated `IRFunction`.

It also contains analysis information associated with individual basic blocks.

### 9.3 CFG Construction and Analysis

**Location:** `sair/cfg/analysis/`

The CFG analysis subsystem provides operations for constructing and examining control-flow graphs.

Its responsibilities include:

- Creating control-flow edges.
- Identifying predecessors.
- Identifying successors.
- Finding entry blocks.
- Finding exit blocks.
- Determining reachable blocks.
- Computing reverse postorder.

The current CFG builder operates on IR functions.

### 9.4 Data Flow Analysis

**Location:** `sair/cfg/analysis/dataflow/`

Data Flow Analysis propagates program information through the CFG.

In the current implementation, its primary state is `MemoryState`.

Its responsibilities include:

- Retrieving block entry states.
- Retrieving block exit states.
- Updating block states.
- Cloning states.
- Comparing states.
- Applying instruction transfer functions.
- Applying block transfer functions.
- Processing allocation operations.
- Processing deallocation operations.
- Processing pointer assignments and references.

The analysis computes how memory information changes as execution progresses through the control-flow graph.

### 9.5 DataFlowSolver

**Location:** `sair/cfg/analysis/dataflow/solver/`

`DataFlowSolver` manages the iterative execution of Data Flow Analysis.

Its responsibilities include:

- Maintaining a worklist.
- Processing basic blocks.
- Merging predecessor states.
- Re-evaluating blocks when their input states change.
- Scheduling successor blocks for further analysis.

The solver provides a reusable mechanism for propagating analysis information across the CFG.

### 9.6 Individual Safety Analyses

**Location:** `sair/analyses/`

Individual analyses implement specific memory-safety checks on top of shared infrastructure.

This separation allows new analyses to reuse the CFG, Data Flow Analysis, and Memory State subsystems.

#### UAF Analysis

**Location:** `sair/analyses/uaf/`

The Use-After-Free analysis identifies invalid operations involving memory that has already been deallocated or may have been deallocated.

Its current result categories include:

| Result | Meaning |
|---|---|
| `SAFE` | No identified UAF violation |
| `USE_AFTER_FREE` | Confirmed use-after-free |
| `DOUBLE_FREE` | Repeated deallocation |
| `POSSIBLE_UAF` | Potential use-after-free |
| `UNKNOWN` | Insufficient information |

The analyzer provides operations for:

- Analyzing instructions.
- Checking pointer dereferences.
- Checking pointer usage.
- Resolving pointer targets.
- Analyzing deallocation.
- Analyzing function calls.
- Analyzing return instructions.

UAF analysis uses the shared Memory State representation.

Its purpose is to identify memory-related violations without duplicating the underlying memory model.

### 9.7 Borrow Infrastructure

**Location:** `safetifier/borrow/`

The Borrow subsystem contains the initial infrastructure for modeling borrowing relationships.

It is intended to provide a foundation for analyzing reference and borrowing-related memory rules.

It is separate from the current SAIR UAF analysis implementation.

The full borrow-analysis architecture and its integration with other Safetifier components remain under development.

---

## 10. Diagnostics

**Location:** `compiler/tkc_diagnostics/`

Diagnostics provides shared infrastructure for compiler diagnostic information.

Its purpose is to establish a consistent mechanism for representing and reporting compiler messages.

Current structure:

```text
tkc_diagnostics/
|
+-- CMakeLists.txt
+-- diagnostic_types.hxx
+-- diagnostics_definitions.hxx
|
+-- src/
    +-- diagnostic_code_generator.cxx
```

### 10.1 Diagnostic Types

The current diagnostic infrastructure defines:

#### Subsystems

- `lexer`
- `parser`
- `semantic`
- `safetifier`
- `limits`
- `source_loader`
- `linker`

#### Diagnostic Levels

- `error`
- `warning`
- `help`
- `internal`
- `fatal`

### 10.2 Diagnostic Information

The current diagnostic representation contains:

- Subsystem identifier.
- Diagnostic level.
- Source location.

The subsystem is intended to provide a consistent diagnostic interface across compiler components.

The complete integration of diagnostics into all compiler stages remains under development.

---

## 11. Build Architecture

TK-Language uses CMake as its build system.

The project requires C++20 and currently configures GCC as its intended compiler.

### 11.1 Build Configuration

Important build files:

| File | Responsibility |
|---|---|
| `CMakeLists.txt` | Root project configuration |
| `cmake/compiler_options.cmake` | Shared compiler options |
| Component `CMakeLists.txt` files | Component-specific targets and dependencies |

### 11.2 Component Targets

The current CMake configuration defines component libraries including:

- `tkc_lexer`
- `tkc_parser`
- `tkc_file_source`
- `tkc_include_sourcre_get`
- `tkc_ir`
- `tkc_semantic`
- `tkc_sftr_sair`
- `tkc_sftr_state`
- `tkc_sftr_uaf_analysis`
- `tkc_diagnostic`

An interface target, `tkc_includes`, is used to provide shared include directories.

The component build configuration is evolving alongside the compiler architecture.

### 11.3 Build Responsibilities

The root CMake configuration coordinates the project build.

Individual components should define their own implementation sources and dependencies.

Dependencies should be declared through `target_link_libraries` rather than duplicated globally across unrelated components.

The long-term objective is to keep each compiler subsystem independently buildable and maintainable.

### 11.4 Compiler Options

Shared compiler options are defined in:

`cmake/compiler_options.cmake`

The current configuration includes GCC warning options and configuration-dependent optimization levels.

---

## 12. Testing Architecture

**Location:** `tests/`

Tests are maintained separately from compiler implementation.

The project uses CTest for test registration and execution.

Currently registered tests include:

- Lexer tests.
- SourceLoader tests.

SourceLoader fixtures are located in:

```text
tests/fixtures/source_loader/
```

### 12.1 Testing Responsibilities

Testing is intended to cover individual compiler components as they mature.

Relevant areas include:

- Source loading.
- Lexical analysis.
- Parsing.
- AST construction.
- Semantic validation.
- Type System.
- IR construction.
- CFG construction.
- Data Flow Analysis.
- Memory State.
- Memory State merging.
- UAF analysis.
- Diagnostics.

The list represents intended testing coverage, not a claim that every subsystem already has a complete test suite.

### 12.2 Testing Principles

- Tests should verify observable component behavior.
- Regression tests should accompany fixes to previously identified problems.
- Components should be independently testable wherever practical.
- Test fixtures should remain separate from production implementation.
- New functionality should receive appropriate test coverage.

---

## 13. Architectural Boundaries and Invariants

The following boundaries define the intended organization of TK-Language.

### 13.1 Frontend Independence

Lexer, Parser, AST, and SourceLoader have separate responsibilities.

Source acquisition must not become semantic validation.

Lexical analysis must not construct AST structures.

Parsing must not replace Semantic Analysis.

### 13.2 AST and IR Separation

AST represents source-level syntax.

IR represents compiler-level operations.

Their data structures and responsibilities must remain independent.

### 13.3 Semantic Analysis and Safetifier Separation

Semantic Analysis validates language semantics.

Safetifier verifies memory-related safety properties.

These responsibilities must not be unnecessarily coupled.

### 13.4 IR as a Compiler Boundary

IR provides an intermediate representation independent of frontend implementation details.

IR-level analysis should operate on IR rather than depend directly on Parser internals.

### 13.5 SAIR and Safetifier Separation

SAIR is a subsystem of Safetifier, not an independent replacement for it.

SAIR provides IR-oriented analysis, while Safetifier owns the broader reusable memory-verification infrastructure.

### 13.6 Shared Memory Infrastructure

Memory State and MemoryStateMerger provide reusable memory representations and operations.

Individual analyses should reuse these structures rather than maintain independent, incompatible memory models.

### 13.7 Analysis Reusability

CFG, Data Flow Analysis, and DataFlowSolver should remain reusable infrastructure.

Individual analyses should implement their own verification rules without duplicating graph construction and state propagation.

### 13.8 Explicit Ownership

Compiler components must define clear ownership of their data structures and resources.

Non-owning references must not outlive the objects they reference.

This is especially important for structures such as CFG, which retain references to IR functions.

### 13.9 Representation Independence

Source-level types, semantic types, and IR types have different responsibilities.

Their representations should not become unnecessarily coupled.

Conversions between them should be implemented through explicit compiler operations.

### 13.10 Modular Build Configuration

Each component should maintain a clear build boundary.

The root CMake configuration should coordinate the overall build without taking ownership of every component's internal implementation.

---

## 14. Current Development Status

TK-Language is under active development.

The repository currently contains implementations and foundations for the following areas:

| Component | Status |
|---|---|
| SourceLoader | Implemented foundation |
| Lexer | Implemented |
| Parser | Implemented foundation |
| AST | Implemented |
| Semantic Analyzer | Implemented foundation |
| Type System | Implemented foundation |
| Symbol Infrastructure | Implemented foundation |
| IR Structures | Implemented foundation |
| IRBuilder | Implemented foundation |
| CFG Engine | Implemented foundation |
| CFG Analysis | Implemented foundation |
| Data Flow Analysis | Implemented foundation |
| DataFlowSolver | Implemented foundation |
| Memory State | Implemented foundation |
| MemoryStateMerger | Implemented foundation |
| UAF Analysis | In development |
| Borrow Infrastructure | Initial foundation |
| Diagnostics | Initial foundation |
| Backend | Planned |
| Complete Compilation Pipeline | In development |

The existence of a component does not necessarily indicate that all of its functionality, tests, or integrations are complete.

---

## 15. Future Architectural Direction

The long-term development direction includes:

- Completing frontend integration.
- Completing Semantic Analysis.
- Establishing AST-to-IR lowering.
- Strengthening IR verification.
- Developing Safetifier as a reusable library.
- Defining stable interfaces for Safetifier consumers.
- Expanding SAIR analysis capabilities.
- Improving UAF analysis.
- Developing borrowing-related safety verification.
- Expanding memory-related static analysis.
- Integrating Diagnostics across compiler components.
- Developing target-specific code generation.
- Expanding unit and integration testing.

These points describe development goals rather than existing functionality.

The architecture should evolve through explicit interfaces, stable component boundaries, and well-defined responsibilities.

Unnecessary architectural restructuring should be avoided when existing component boundaries are sufficient.

---

## 16. Related Documentation

Additional technical documentation is maintained in `docs/`.

| Directory | Subject |
|---|---|
| `docs/ast/` | AST structures |
| `docs/frontend/` | Source loading and Parser |
| `docs/ir/` | Intermediate Representation |
| `docs/safetifier/` | CFG, Memory State, UAF |
| `docs/semantic/` | Semantic Analysis |

For development guidelines, see `CONTRIBUTING.md`.

For project information, see `README.md`.

---

**TK-Language — Toolchain Kit Initiative**

*Build the tools. Define the infrastructure. Shape the future.*