# TK-Language Architecture

## 1. Overview

TK-Language is a programming language and compiler developed as part of the Toolchain Kit Initiative (TKI).

The compiler (`tkc`) is implemented in C++20 and follows a modular architecture. Its internal structure separates source processing, semantic validation, intermediate representation, and static safety analysis into independently organized components.

The architecture is built around several principles:

- **Modularity:** Each compiler component has a clearly defined responsibility and its own implementation boundary.
- **Separation of concerns:** Lexical analysis, parsing, semantic validation, IR construction, and static analysis are separate stages.
- **Representation independence:** Source syntax, AST, semantic types, and IR use distinct representations.
- **Explicit dependencies:** Components communicate through their interfaces rather than relying on unrelated internal implementation details.
- **Extensibility:** Individual components can evolve without requiring unnecessary changes throughout the compiler.
- **Static verification:** Program properties and potential memory safety violations are analyzed before execution.

## 2. High-Level Architecture

The compiler is organized into four primary subsystems:

1. **Frontend** (`tkc_frontend`)
2. **IR Middleend** (`tkc_ir_middleend`)
3. **Semantic Analysis** (`tkc_static_analysis/semantic`)
4. **Safetifier** (`tkc_static_analysis/safetifier`)

Each subsystem owns a distinct part of the compilation infrastructure.

### 2.1 Architectural Overview

```text
                    TK-Language Source
                            |
                            v
                 +----------------------+
                 |       Frontend       |
                 |                      |
                 |    SourceLoader      |
                 |        Lexer         |
                 |        Parser        |
                 |         AST          |
                 +----------------------+
                            |
                            v
                 +----------------------+
                 |   Semantic Analysis  |
                 |                      |
                 |     Type System      |
                 |    Symbol Table      |
                 |   Semantic Analyzer  |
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
                 |         CFG          |
                 |     Data Flow        |
                 |     Memory State     |
                 |    Safety Analyses   |
                 +----------------------+
                            |
                            v
                 +----------------------+
                 |    Future Backend    |
                 |                      |
                 |    Code Generation   |
                 +----------------------+
```

This diagram represents the architectural organization and intended data flow. It does not imply that every stage is already integrated into a complete compilation pipeline.

## 3. Repository Structure

The compiler implementation resides in `compiler/`.

```text
compiler/
|
+-- tkc_frontend/
|   |
|   +-- common/
|   |   +-- file/
|   |   +-- getSource/
|   |   +-- sourcepos.hxx
|   |
|   +-- ast/
|   |   +-- ast.hxx
|   |   +-- exprs.hxx
|   |   +-- stmts.hxx
|   |
|   +-- lexer/
|   |   +-- src/
|   |   +-- CMakeLists.txt
|   |   +-- lexer.hxx
|   |   +-- tokens.hxx
|   |
|   +-- parser/
|       +-- CMakeLists.txt
|       +-- parser.hxx
|       +-- parser.cxx
|
+-- tkc_ir_middleend/
|   +-- CMakeLists.txt
|   +-- ir/
|       +-- ir.hxx
|       +-- ir.cxx
|       +-- irfuncs.hxx
|       +-- allocfree.cxx
|
+-- tkc_static_analysis/
    |
    +-- semantic/
    |   +-- CMakeLists.txt
    |   +-- Type/
    |   +-- analyzer/
    |   +-- symbol/
    |   +-- symboltable/
    |
    +-- safetifier/
        +-- CMakeLists.txt
        +-- CFG/
        |   +-- analysis/
        |   |   +-- dataflow/
        |   |       +-- solver/
        |   |
        |   +-- engine/
        |   +-- errors/
        |
        +-- analyses/
        |   +-- borrow/
        |   |   +-- MemoryModel/
        |   |
        |   +-- uaf/
        |
        +-- state/
```

Additional repository directories:

```text
tests/          Compiler tests
docs/           Technical documentation
assets/         Project assets
```

The compiler modules maintain their own `CMakeLists.txt` files. The root CMake configuration coordinates their inclusion and provides shared build configuration.

## 4. Frontend Architecture

Location: `compiler/tkc_frontend/`

The Frontend is responsible for transforming source files into structured syntactic representations.

It consists of four primary components:

- Common infrastructure
- SourceLoader
- Lexer
- Parser and AST

### 4.1 Common Infrastructure

Location: `common/`

Common provides infrastructure shared by frontend components.

Its responsibilities include:

- Source file handling.
- File-related utilities.
- Source loading support.
- Source position information.
- Shared frontend functionality.

The directory is not responsible for parsing language semantics or generating intermediate representation.

### 4.2 SourceLoader

Location: `common/getSource/`

SourceLoader manages the acquisition and preparation of source files.

Its responsibilities include:

- Reading source files.
- Processing `inc` directives.
- Resolving `use` directives.
- Loading imported modules.
- Expanding dependencies.
- Detecting circular dependencies.
- Managing recursive inclusion.

SourceLoader prepares source input for subsequent lexical and syntactic processing.

### 4.3 Lexer

Location: `lexer/`

The Lexer transforms source text into a sequence of tokens.

Its responsibilities include recognizing:

- Keywords.
- Identifiers.
- Numeric literals.
- String and character literals.
- Operators.
- Punctuation.
- Comments and whitespace.

The resulting token stream contains lexical information required by the Parser.

The Lexer does not construct AST nodes or perform semantic validation.

Its implementation is organized as an independent CMake library.

### 4.4 Parser

Location: `parser/`

The Parser implements recursive descent parsing.

It consumes tokens and constructs the Abstract Syntax Tree.

Its responsibilities include:

- Declaration parsing.
- Function parsing.
- Variable declaration parsing.
- Statement parsing.
- Expression parsing.
- Type parsing.
- Function call parsing.
- Memory operation parsing.

Expression parsing follows operator precedence rules.

The Parser is responsible for syntactic correctness and AST construction, not semantic validation.

It is maintained as an independent compiler component.

### 4.5 Abstract Syntax Tree

Location: `ast/`

The AST represents the syntactic structure of a TK-Language program.

It separates expressions and statements into dedicated node hierarchies.

**Expression hierarchy**

Expression nodes represent computations and values, including:

- `LiteralExpr`
- `VariableExpr`
- `BinaryExpr`
- `UnaryExpr`
- `groupingExpr`
- `assignmentExpr`
- `callExpr`
- `newExpr`
- `delExpr`

**Statement hierarchy**

Statement nodes represent program structures, including:

- `Blockstmt`
- `Ifstmt`
- `varDeclStmt`
- `whileStmt`
- `expressionstmt`
- `forStmt`
- `returnstmt`
- `fnstmt`

AST nodes use explicit ownership through `std::unique_ptr`.

The AST also contains source-level type information, including base types, pointer depth, and reference information.

The AST is a frontend representation and must remain conceptually separate from IR.

## 5. Semantic Analysis

Location: `compiler/tkc_static_analysis/semantic/`

Semantic Analysis validates the meaning of syntactically valid programs.

It operates on frontend representations and checks whether declarations, expressions, and statements satisfy TK-Language semantic rules.

Its primary components are:

### 5.1 Type System

Location: `semantic/Type/`

The Type System provides the compiler's internal representation of types.

Its responsibilities include:

- Type representation.
- Pointer and reference construction.
- Type comparison.
- Type compatibility.
- Value type resolution.
- Type validation.
- Type-to-string conversion.

The Type System provides shared type information for semantic validation.

### 5.2 Semantic Analyzer

Location: `semantic/analyzer/`

The Semantic Analyzer performs semantic validation.

Its responsibilities include:

- Variable declaration validation.
- Function validation.
- Expression validation.
- Statement validation.
- Return type checking.
- Scope-related checks.
- LValue validation.
- Type compatibility checks.

It ensures that syntactically valid programs also satisfy the language's semantic requirements.

### 5.3 Symbol Infrastructure

Locations:

- `semantic/symbol/`
- `semantic/symboltable/`

The symbol infrastructure manages information about declared program entities.

Its responsibilities include:

- Symbol declaration.
- Symbol lookup.
- Scope management.
- Symbol information storage.
- Nested scope resolution.

The symbol table provides the Semantic Analyzer with the information required to resolve identifiers and declarations.

## 6. IR Middleend

Location: `compiler/tkc_ir_middleend/`

The IR Middleend provides an intermediate representation for TK-Language programs.

Its purpose is to represent program operations independently of their original source syntax.

IR acts as a boundary between frontend-specific representations and subsequent compiler infrastructure.

### 6.1 IR Structure

The primary IR structures include:

- `IRModule`
- `IRFunction`
- `BasicBlock`
- `IRInstruction`
- `IRValue`

Their general relationship is:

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

### 6.2 IR Types

The current IR type representation includes:

- `VOID`
- `I8`
- `I16`
- `I32`
- `I64`
- `F32`
- `F64`
- `PTR`

IR values are identified by numeric IDs and carry associated type information.

### 6.3 IR Instructions

The instruction set contains several categories:

| Category | Instructions |
|---|---|
| Arithmetic | `ADD`, `SUB`, `MUL`, `DIV` |
| Memory | `LOAD`, `STORE` |
| Allocation | `ALLOC`, `FREE` |
| Functions | `CALL`, `RET` |
| Control Flow | `JMP`, `BR` |
| Constants | `CONST` |

Instructions may contain operands, optional results, branch targets, constants, and callee information.

### 6.4 IRBuilder

`IRBuilder` provides infrastructure for constructing IR modules.

Its responsibilities include:

- Creating functions.
- Managing basic blocks.
- Managing the current function.
- Managing insertion points.
- Generating unique IR values.
- Emitting instructions.
- Constructing arithmetic operations.
- Constructing memory operations.
- Providing IR validation infrastructure.

IRBuilder is responsible for IR construction rather than frontend parsing or semantic validation.

The complete AST-to-IR lowering pipeline remains a separate integration concern.

## 7. Safetifier Architecture

Location: `compiler/tkc_static_analysis/safetifier/`

Safetifier is TK-Language's static safety-analysis subsystem.

Its purpose is to analyze program operations and identify potentially unsafe behavior before execution.

Unlike Semantic Analysis, which validates language semantics, Safetifier focuses on program state, memory operations, control flow, and safety properties.

Its architecture is organized into several cooperating components:

- CFG
- Data Flow Analysis
- Data Flow Solver
- Memory State
- Memory State Merger
- Individual Safety Analyses

### 7.1 Control Flow Graph

Location: `safetifier/CFG/`

The CFG subsystem represents the control flow of IR functions.

Its primary structures include:

- `control_flow_graph`
- `basic_block`
- `edge`

The CFG Builder converts an IR function into a graph containing basic blocks and control-flow edges.

Supported edge types include:

- `NORMAL`
- `TRUE_BRANCH`
- `FALSE_BRANCH`

The CFG provides operations for:

- Successor lookup.
- Predecessor lookup.
- Reachability analysis.
- Entry and exit block identification.
- Reverse postorder traversal.

The CFG references its original IR function without owning it. The IR function must therefore remain alive while the graph is in use.

### 7.2 Data Flow Analysis

Location: `safetifier/CFG/analysis/dataflow/`

Data Flow Analysis propagates program state across the CFG.

Each basic block maintains two analysis states:

- `IN` — state entering the block.
- `OUT` — state leaving the block.

Transfer functions process IR instructions and calculate their effects on the tracked state.

The analysis supports propagation across branches and loops.

### 7.3 Data Flow Solver

Location: `safetifier/CFG/analysis/dataflow/solver/`

`DataFlowSolver` provides the iterative worklist-based analysis infrastructure.

Its general algorithm is:

1. Initialize the entry block.
2. Traverse reachable blocks.
3. Initialize the worklist.
4. Merge predecessor output states.
5. Apply block transfer functions.
6. Compare the resulting states.
7. Revisit successor blocks when their input state changes.
8. Continue until a fixed point is reached.

The solver provides a reusable mechanism for propagating analysis information through control flow.

### 7.4 Memory State

Location: `safetifier/state/`

The Memory State subsystem represents allocation and pointer information during static analysis.

Its primary structure is `MemoryState`.

It tracks:

- Memory allocations.
- Pointer relationships.
- Allocation identifiers.
- Allocation lifecycle states.
- Pointer states.

Allocation states include:

- `LIVE`
- `FREED`
- `MAYBE_FREED`
- `ESCAPED`
- `UNKNOWN`

Pointer states include:

- `NULLPTR`
- `VALID`
- `DANGLING`
- `UNKNOWN`

Memory State provides operations for creating allocations, freeing allocations, binding pointers, copying pointer information, and resolving pointer states.

### 7.5 Memory State Merging

`MemoryStateMerger` combines memory states originating from different execution paths.

Its purpose is to preserve information about program state when multiple control-flow branches converge.

For example, if an allocation remains alive on one branch but is freed on another, the merged state can represent the allocation as `MAYBE_FREED`.

This allows subsequent analyses to reason about uncertainty introduced by control flow.

### 7.6 Safety Analyses

Location: `safetifier/analyses/`

Individual safety analyses are organized separately from the shared CFG, solver, and memory-state infrastructure.

This separation allows different analyses to reuse common program-state and control-flow mechanisms.

**Use-After-Free Analysis**

Location: `analyses/uaf/`

The UAF analysis identifies invalid memory operations involving deallocated allocations.

Its analysis results include:

- `SAFE`
- `USE_AFTER_FREE`
- `DOUBLE_FREE`
- `POSSIBLE_UAF`
- `UNKNOWN`

Its responsibilities include evaluating:

- Pointer dereferences.
- Pointer usage.
- Memory deallocation.
- Function calls.
- Return operations.
- IR instructions.

**Borrow Analysis**

Location: `analyses/borrow/`

The Borrow subsystem provides infrastructure for representing borrowing relationships.

Its data structures include:

- `BorrowKind`
- `BorrowInfo`
- `borrowState`

Borrow kinds include:

- `SHARED`
- `MUTABLE`

`BorrowInfo` represents information about the borrowing variable, target allocation, borrow kind, and associated mutable-borrow information.

The subsystem provides the foundation for validating borrowing relationships and mutable borrowing rules.

## 8. Backend Architecture

The Backend is responsible for transforming intermediate representation into target-specific machine code.

Its intended responsibilities include:

- IR consumption.
- Instruction selection.
- Target-specific code generation.
- Register allocation.
- Machine-level output generation.

The Backend is designed to operate on IR rather than directly processing frontend AST structures.

This keeps target-specific implementation independent from lexical analysis, parsing, and semantic validation.

Code generation is not yet implemented.

## 9. Build System Architecture

TK-Language uses CMake as its build system.

The project follows a modular CMake organization in which compiler components maintain their own `CMakeLists.txt` files.

### 9.1 Root CMake Configuration

The root `CMakeLists.txt` is responsible for:

- Project configuration.
- C++ standard configuration.
- Including compiler subdirectories.
- Shared include configuration.
- Test configuration.

It coordinates the individual compiler components through `add_subdirectory()`.

### 9.2 Component CMake Configuration

Each independently organized compiler component defines its own build configuration.

For example:

```text
compiler/
|
+-- tkc_frontend/
|   +-- lexer/
|   |   +-- CMakeLists.txt
|   |
|   +-- parser/
|       +-- CMakeLists.txt
|
+-- tkc_ir_middleend/
|   +-- CMakeLists.txt
|
+-- tkc_static_analysis/
    |
    +-- semantic/
    |   +-- CMakeLists.txt
    |
    +-- safetifier/
        +-- CMakeLists.txt
```

Component-level CMake configurations are responsible for defining their respective build targets and target-specific configuration.

The root build configuration coordinates these targets and provides shared include infrastructure through `tkc_includes`.

This organization keeps component build definitions close to their implementations and reduces the need to maintain one centralized list of all compiler source files.

## 10. Testing Architecture

Location: `tests/`

Tests are maintained separately from compiler implementation.

The project uses CTest for test registration and execution.

Testing is organized around individual compiler components.

Relevant testing areas include:

- Lexer.
- Parser.
- AST construction.
- Semantic Analysis.
- Type System.
- IR construction.
- CFG construction.
- Data Flow Analysis.
- Memory State.
- Safetifier analyses.

Regression tests should accompany fixes to previously identified compiler issues.

Each component should be testable independently wherever practical.

## 11. Architectural Boundaries and Invariants

The following boundaries define the intended organization of TK-Language.

### 11.1 Frontend Independence

The Lexer is responsible for tokenization, while the Parser is responsible for syntactic analysis.

Neither component should perform the responsibilities of Semantic Analysis.

### 11.2 AST and IR Separation

AST and IR represent different stages of program processing.

AST describes source-level syntax, while IR describes compiler-level operations.

Neither representation should be treated as a replacement for the other.

### 11.3 Semantic Analysis and Safetifier Separation

Semantic Analysis validates language rules, declarations, types, and scopes.

Safetifier analyzes program state, memory operations, control flow, and safety properties.

Their responsibilities must remain separate.

### 11.4 IR as a Compiler Boundary

IR provides an intermediate representation independent of frontend implementation details.

Subsequent compiler infrastructure should consume IR rather than depend directly on Parser internals.

### 11.5 Shared Analysis Infrastructure

CFG, Data Flow Analysis, Memory State, and their associated utilities provide reusable infrastructure.

Individual safety analyses should build on these shared mechanisms instead of duplicating their responsibilities.

### 11.6 Modular Build Configuration

Compiler components maintain their own build configuration.

The root CMake configuration coordinates the overall build rather than owning every component's internal source definition.

### 11.7 Explicit Ownership

Components should define clear ownership of their data structures and resources.

Non-owning references must not outlive the objects they reference.

## 12. Development Status

TK-Language is under active development.

The repository contains implementations and foundations for:

- Frontend infrastructure.
- Lexical analysis.
- Recursive descent parsing.
- AST representation.
- Semantic Analysis.
- Type System.
- Symbol infrastructure.
- IR representation.
- IR construction.
- CFG infrastructure.
- Data Flow Analysis.
- Memory State tracking.
- Initial UAF analysis.
- Borrow analysis infrastructure.
- Modular CMake configuration.

The complete integration of all compiler subsystems remains under development.

The architecture is designed to allow these components to mature independently while maintaining clear interfaces and responsibilities.

---

**TK-Language — Toolchain Kit Initiative**

Build the tools. Define the infrastructure. Shape the future.