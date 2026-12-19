# TK-Language Architecture

## 1. Overview

TK-Language is an independent programming language and compiler developed as part of the Toolchain Kit Initiative (TKI).

The compiler (`tkc`) is implemented in C++20 and follows a modular architecture that separates source processing, semantic validation, intermediate representation, and static safety analysis.

The architecture is designed around the following principles:

- **Modularity:** Each subsystem has a clearly defined responsibility and implementation boundary.
- **Separation of Concerns:** Parsing, semantic validation, IR construction, and static analysis operate as distinct compiler responsibilities.
- **Representation Independence:** AST, semantic types, and IR maintain separate representations of program information.
- **Explicit Dependencies:** Compiler components communicate through defined interfaces.
- **Extensibility:** Individual subsystems can evolve without unnecessary changes to unrelated components.
- **Static Verification:** Program properties and memory safety conditions are analyzed before execution.
- **Predictability:** Compiler behavior should be understandable and deterministic wherever possible.

The current implementation provides foundations for the frontend, semantic analysis, IR infrastructure, and Safetifier. Complete integration of these subsystems remains under development.

---

## 2. High-Level Architecture

TK-Language is organized into three major architectural areas:

1. Frontend (`tkc_frontend`)
2. Intermediate Representation (`tkc_ir_middleend`)
3. Static Analysis (`tkc_static_analysis`)

The Static Analysis subsystem contains two independently organized components:

- Semantic Analysis
- Safetifier

### 2.1 Architectural Overview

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
                            |
                            v
                      Native Binary
```

**Important:** This diagram represents the intended architectural organization and processing direction. It does not indicate that every stage is currently connected into a complete executable compilation pipeline.

### 2.2 Component Dependencies

The intended dependency relationships are:

- Frontend produces source-level representations.
- Semantic Analysis validates program meaning and type information.
- IR Middleend provides a representation independent of source syntax.
- Safetifier consumes IR-related information for static program analysis.
- Backend will consume IR to produce target-specific machine code.

Compiler components should avoid unnecessary dependencies on the internal implementation of unrelated subsystems.

---

## 3. Repository Structure

The compiler implementation is located in `compiler/`.

### 3.1 Current Directory Structure

```text
compiler/
|
+-- tkc_frontend/
|   |
|   +-- CMakeLists.txt
|   |
|   +-- ast/
|   |   +-- ast.hxx
|   |   +-- exprs.hxx
|   |   +-- stmts.hxx
|   |
|   +-- common/
|   |   |
|   |   +-- CMakeLists.txt
|   |   |
|   |   +-- file/
|   |   |   +-- file.cxx
|   |   |   +-- file.hxx
|   |   |
|   |   +-- source/
|   |   |   +-- source_loader.cxx
|   |   |   +-- source_loader.hxx
|   |   |
|   |   +-- sourcepos.hxx
|   |
|   +-- lexer/
|   |   |
|   |   +-- CMakeLists.txt
|   |   +-- lexer.hxx
|   |   +-- tokens.hxx
|   |   |
|   |   +-- src/
|   |       +-- lexer.cxx
|   |
|   +-- parser/
|       |
|       +-- CMakeLists.txt
|       +-- parser.hxx
|       |
|       +-- src/
|           +-- parser.cxx
|           +-- memory.cxx
|
+-- tkc_static_analysis/
|   |
|   +-- semantic/
|   |   |
|   |   +-- CMakeLists.txt
|   |   |
|   |   +-- analyzer/
|   |   |   +-- analyzer.cxx
|   |   |   +-- analyzer.hxx
|   |   |
|   |   +-- type/
|   |   |   +-- type.cxx
|   |   |   +-- type.hxx
|   |   |
|   |   +-- symbol/
|   |   |   +-- symbol.cxx
|   |   |   +-- symbol.hxx
|   |   |
|   |   +-- symboltable/
|   |       +-- smb.cxx
|   |       +-- smbtable.hxx
|   |
|   +-- safetifier/
|       |
|       +-- CMakeLists.txt
|       |
|       +-- cfg/
|       |   |
|       |   +-- CMakeLists.txt
|       |   |
|       |   +-- engine/
|       |   |   +-- cfg.hxx
|       |   |   +-- edge.h
|       |   |
|       |   +-- analysis/
|       |       +-- cfg.cpp
|       |       +-- cfg.h
|       |       |
|       |       +-- dataflow/
|       |           +-- dataflow.cxx
|       |           +-- dataflowstate.cxx
|       |           +-- transferFunctions.cxx
|       |           |
|       |           +-- solver/
|       |               +-- solver.cxx
|       |               +-- solver.hxx
|       |
|       +-- state/
|       |   |
|       |   +-- CMakeLists.txt
|       |   +-- memory_state.h
|       |   +-- memory_state_merging.h
|       |   |
|       |   +-- src/
|       |       +-- allocation.cxx
|       |       +-- memory_state_merging.cpp
|       |       +-- pointer.cpp
|       |
|       +-- analyses/
|           |
|           +-- CMakeLists.txt
|           |
|           +-- borrow/
|           |   |
|           |   +-- MemoryModel/
|           |       +-- state.h
|           |
|           +-- uaf/
|               +-- uaf.cpp
|               +-- uafState.h
|               +-- uaf_methods.h
|
+-- tkc_ir_middleend/
    |
    +-- CMakeLists.txt
    |
    +-- ir/
        +-- ir.hxx
        +-- ir.cxx
        +-- ir_methods.hxx
        +-- alloc_free.cxx
```

Additional repository directories:

```text
tests/       Compiler tests and fixtures
docs/        Technical documentation
assets/      Project assets
```

The directory structure reflects the current implementation rather than every planned subsystem.

---

## 4. Frontend Architecture

Location: `compiler/tkc_frontend/`

The Frontend is responsible for transforming source files into structured representations that subsequent compiler components can process.

Its architecture consists of:

1. Common Infrastructure
2. SourceLoader
3. Lexer
4. Parser
5. Abstract Syntax Tree

### 4.1 Common Infrastructure

Location: `compiler/tkc_frontend/common/`

The Common subsystem contains shared infrastructure used by frontend components.

Its current organization includes:

- `file/`
- `source/`
- `sourcepos.hxx`

#### File

Location: `common/file/`

Provides file-related functionality.

Its responsibility is to support reading source files for subsequent processing.

#### Source Position

`sourcepos.hxx` provides source-position-related infrastructure.

Source positions are intended to help compiler components associate program information with locations in source files.

#### Common Boundaries

Common infrastructure should not take responsibility for semantic validation, IR construction, or static safety analysis.

### 4.2 SourceLoader

Location: `common/source/`

SourceLoader manages source-file acquisition, dependency resolution, and recursive source expansion.

Its primary interface is:

```cpp
class SourceLoader {
public:
    std::vector<token> load(const Path& entryFile);
};
```

SourceLoader is responsible for:

- Reading source files.
- Processing `inc` directives.
- Resolving `use` directives.
- Loading standard library modules.
- Expanding imported source files.
- Detecting circular dependencies.
- Preventing duplicate standard library imports.
- Managing recursive inclusion.
- Enforcing maximum include depth.

SourceLoader uses the Lexer internally to tokenize individual source files.

The resulting token stream is prepared for Parser consumption.

#### Dependency Management

SourceLoader maintains:

- An include stack for detecting circular dependencies.
- A collection of successfully imported modules.
- A shared output token sequence.

The current implementation also normalizes source paths before processing them.

This provides a centralized mechanism for source acquisition and dependency expansion.

### 4.3 Lexer

Location: `compiler/tkc_frontend/lexer/`

The Lexer transforms source text into a sequence of tokens.

Its primary implementation is located in:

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

The Lexer provides tokenization interfaces through its `lexer` class.

Its output is a sequence of `token` structures containing token types and lexemes.

The Lexer does not construct AST nodes or perform semantic validation.

### 4.4 Parser

Location: `compiler/tkc_frontend/parser/`

The Parser implements recursive descent parsing.

It consumes a token sequence and constructs an Abstract Syntax Tree.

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

The Parser uses precedence-based expression parsing.

Its expression hierarchy includes:

- Assignment.
- Logical OR.
- Logical AND.
- Equality.
- Comparison.
- Arithmetic terms.
- Arithmetic factors.
- Unary expressions.
- Function calls.
- Primary expressions.

The Parser also validates syntactic properties such as assignment targets.

Parser responsibilities are limited to syntax and AST construction.

Semantic compatibility, symbol resolution, and deeper type validation belong to Semantic Analysis.

### 4.5 Abstract Syntax Tree

Location: `compiler/tkc_frontend/ast/`

The AST represents the syntactic structure of TK-Language programs.

It is separated into expression and statement hierarchies.

#### Expression Hierarchy

Location: `ast/exprs.hxx`

Current expression structures include:

- `LiteralExpr`
- `VariableExpr`
- `BinaryExpr`
- `UnaryExpr`
- `groupingExpr`
- `assignmentExpr`
- `callExpr`
- `newExpr`
- `delExpr`

The AST also defines `typeinfo`, which represents source-level type information.

Its current fields include:

- Base type.
- Pointer depth.
- Reference information.

#### Statement Hierarchy

Location: `ast/stmts.hxx`

Current statement structures include:

- `Blockstmt`
- `Ifstmt`
- `varDeclStmt`
- `whileStmt`
- `expressionstmt`
- `forStmt`
- `returnstmt`
- `fnstmt`

The AST also contains structures for function parameters and complete programs.

#### Ownership Model

AST nodes use explicit ownership through:

```cpp
std::unique_ptr
```

This provides ownership of child expressions and statements through their respective parent structures.

The AST is a source-level representation and must remain conceptually separate from IR.

---

## 5. Semantic Analysis

Location: `compiler/tkc_static_analysis/semantic/`

Semantic Analysis validates the meaning of syntactically valid programs.

It is responsible for checking whether declarations, expressions, types, and scopes satisfy TK-Language semantic rules.

The subsystem is divided into four components:

1. Type System
2. Semantic Analyzer
3. Symbol
4. Symbol Table

### 5.1 Type System

Location: `semantic/type/`

The Type System provides the compiler's internal representation and operations for types.

Its responsibilities include:

- Type representation.
- Type comparison.
- Type compatibility.
- Pointer type information.
- Reference type information.
- Type validation.
- Type conversion and resolution.

The Type System provides shared type-related functionality for semantic validation.

It should remain independent from source parsing and target-specific machine representation.

### 5.2 Semantic Analyzer

Location: `semantic/analyzer/`

The Semantic Analyzer performs semantic validation.

Its responsibilities include:

- Variable declaration validation.
- Function declaration validation.
- Expression validation.
- Statement validation.
- Return type checking.
- Scope-related checks.
- LValue validation.
- Type compatibility checks.

The Semantic Analyzer operates on frontend representations and uses symbol and type infrastructure to validate program meaning.

### 5.3 Symbol

Location: `semantic/symbol/`

The Symbol subsystem represents information about declared program entities.

Its responsibilities include storing and managing information associated with declarations.

Symbol information is used by semantic validation and identifier resolution.

### 5.4 Symbol Table

Location: `semantic/symboltable/`

The Symbol Table manages symbol lookup and declaration information.

Its responsibilities include:

- Symbol registration.
- Symbol lookup.
- Scope-related information.
- Access to declared entities.
- Supporting nested declaration resolution.

The Symbol Table provides the Semantic Analyzer with the information required to resolve identifiers.

### 5.5 Semantic Analysis Boundaries

Semantic Analysis and Safetifier have different responsibilities.

Semantic Analysis focuses on the correctness of program meaning.

Safetifier focuses on program state, control flow, memory operations, and static safety properties.

Neither subsystem should become responsible for the other's primary functionality.

---

## 6. IR Middleend

Location: `compiler/tkc_ir_middleend/`

The IR Middleend provides the intermediate representation infrastructure of TK-Language.

Its purpose is to represent program operations independently of their original source syntax.

IR acts as a boundary between frontend-specific representations and subsequent compiler infrastructure.

The current implementation is organized around the `ir/` directory.

### 6.1 IR Core Structures

Location: `ir/ir.hxx`

The primary IR structures include:

- `IRModule`
- `IRFunction`
- `BasicBlock`
- `IRInstruction`
- `IRValue`
- `IRParameter`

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

#### IRModule

Represents a collection of IR functions.

#### IRFunction

Represents an individual function.

It contains:

- Function name.
- Return type.
- Parameters.
- Basic blocks.

#### BasicBlock

Represents a sequence of IR instructions.

Basic blocks are the fundamental units used by subsequent control-flow infrastructure.

#### IRInstruction

Represents an individual compiler operation.

It contains:

- Opcode.
- Optional result.
- Operands.
- Control-flow targets.
- Optional constant.
- Callee information.

#### IRValue

Represents a typed IR value identified by a numeric identifier.

### 6.2 IR Types

The current IR type representation includes:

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

IR types are independent from source-level AST type representation.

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

Instructions provide a structured representation of program operations.

### 6.4 IRBuilder

Location: `ir/ir_methods.hxx`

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

IRBuilder is responsible for IR construction and structural validation.

It does not perform lexical analysis or replace Semantic Analysis.

### 6.5 IR Independence

IR is designed to remain independent of the frontend's internal implementation.

Its representation should provide enough information for subsequent compiler infrastructure without requiring direct access to Parser internals.

The complete AST-to-IR lowering implementation and integration remain separate development tasks.

---

## 7. Safetifier Architecture

Location: `compiler/tkc_static_analysis/safetifier/`

Safetifier is TK-Language's static safety-analysis subsystem.

Its purpose is to analyze program behavior and identify potentially unsafe operations before execution.

Unlike Semantic Analysis, which validates language rules, Safetifier focuses on:

- Control flow.
- Memory state.
- Allocation lifecycle.
- Pointer relationships.
- Memory operations.
- Safety-related program properties.

The current Safetifier architecture consists of three major components:

1. CFG
2. State
3. Analyses

These components cooperate to provide reusable infrastructure for individual safety analyses.

### 7.1 Control Flow Graph

Location: `safetifier/cfg/`

The CFG subsystem represents the control flow of IR functions.

Its architecture is separated into:

```text
cfg/
|
+-- engine/
|   +-- cfg.hxx
|   +-- edge.h
|
+-- analysis/
    +-- cfg.cpp
    +-- cfg.h
    |
    +-- dataflow/
        +-- dataflow.cxx
        +-- dataflowstate.cxx
        +-- transferFunctions.cxx
        |
        +-- solver/
            +-- solver.cxx
            +-- solver.hxx
```

#### CFG Engine

Location: `cfg/engine/`

The engine provides the fundamental control-flow data structures.

Its current structures include:

- `control_flow_graph`
- `basic_block`
- `edge`
- `worklist`

The graph maintains:

- Basic blocks.
- Control-flow edges.
- Entry block information.
- Per-block analysis information.
- A reference to the original IR function.

The graph does not own its referenced IR function.

Consequently, the original IR function must remain alive while the graph is being used.

#### CFG Construction and Analysis

Location: `cfg/analysis/`

The CFG analysis layer provides operations for constructing and traversing control-flow graphs.

Its responsibilities include:

- Building control-flow edges.
- Identifying successors.
- Identifying predecessors.
- Finding entry blocks.
- Finding exit blocks.
- Determining reachable blocks.
- Computing reverse postorder traversal.

The CFG provides the structural foundation required by Data Flow Analysis.

### 7.2 Data Flow Analysis

Location: `cfg/analysis/dataflow/`

Data Flow Analysis propagates program state across the Control Flow Graph.

Each basic block maintains two analysis states:

- `IN` — state entering the block.
- `OUT` — state leaving the block.

Transfer functions process IR instructions and calculate their effects on the tracked state.

The current implementation includes transfer operations for:

- Allocation.
- Deallocation.
- Assignment.
- Pointer assignment.
- References.
- General instruction processing.

The analysis supports propagation across different control-flow paths.

### 7.3 Data Flow Solver

Location: `cfg/analysis/dataflow/solver/`

`DataFlowSolver` provides the iterative worklist-based analysis infrastructure.

Its purpose is to repeatedly propagate and merge program states until the analysis reaches a fixed point.

Its general algorithm is:

1. Initialize the entry block.
2. Determine reachable blocks.
3. Compute reverse postorder.
4. Initialize the worklist.
5. Obtain predecessor output states.
6. Merge predecessor states.
7. Apply block transfer functions.
8. Compare the resulting state with the previous output state.
9. Enqueue successors when the state changes.
10. Continue until the worklist becomes empty.

The solver uses the shared Memory State infrastructure and `MemoryStateMerger`.

This allows different analysis operations to reuse common control-flow propagation mechanisms.

### 7.4 Memory State

Location: `safetifier/state/`

Memory State represents allocation and pointer information during static analysis.

Its primary structure is:

```cpp
struct MemoryState {
    std::unordered_map<
        AllocationId,
        AllocationInfo
    > allocations;

    std::unordered_map<
        VariableId,
        PointerInfo
    > pointers;

    AllocationId nextAllocationId = 1;
};
```

Memory State tracks:

- Memory allocations.
- Allocation identifiers.
- Allocation lifecycle states.
- Pointer relationships.
- Pointer targets.
- Possible null-pointer states.

#### Allocation Information

`AllocationInfo` contains information about an individual allocation.

Its fields include:

- Allocation identifier.
- Allocation state.
- Owner variable.
- Heap allocation information.

Allocation states include:

| State | Meaning |
|---|---|
| `LIVE` | Allocation is currently alive |
| `FREED` | Allocation has been deallocated |
| `MAYBE_FREED` | Allocation may have been deallocated |
| `ESCAPED` | Allocation has escaped the analysis model |
| `UNKNOWN` | Allocation state cannot be determined |

#### Pointer Information

`PointerInfo` represents pointer state and possible allocation targets.

It includes:

- Pointer state.
- A collection of possible allocation targets.
- Possible null-pointer information.

Pointer states include:

| State | Meaning |
|---|---|
| `NULLPTR` | Pointer is null |
| `VALID` | Pointer refers to valid allocation information |
| `DANGLING` | Pointer refers to invalidated memory |
| `UNKNOWN` | Pointer state cannot be determined |

#### Memory State Operations

Memory State provides operations for:

- Creating allocations.
- Freeing allocations.
- Binding pointers.
- Copying pointer information.
- Setting null pointers.
- Resolving pointer states.
- Retrieving allocation and pointer information.

The subsystem provides shared memory information for subsequent safety analyses.

### 7.5 Memory State Merging

Location: `safetifier/state/memory_state_merging.h`

`MemoryStateMerger` combines memory states originating from different execution paths.

Its purpose is to preserve information about program state when multiple control-flow branches converge.

Its responsibilities include:

- Merging allocation information.
- Merging pointer information.
- Combining possible pointer targets.
- Preserving uncertainty.
- Handling states originating from different execution paths.

For example:

```text
Path A:
    Allocation = LIVE

Path B:
    Allocation = FREED

After merging:
    Allocation = MAYBE_FREED
```

This allows subsequent analyses to reason about uncertainty introduced by control flow.

### 7.6 Safety Analyses

Location: `safetifier/analyses/`

Individual safety analyses are organized separately from shared CFG, solver, and Memory State infrastructure.

This separation allows different analyses to reuse common program-state mechanisms without duplicating their implementations.

#### 7.6.1 Use-After-Free Analysis

Location: `analyses/uaf/`

The UAF subsystem analyzes invalid memory operations involving deallocated allocations.

Its implementation includes:

- `uaf.cpp`
- `uafState.h`
- `uaf_methods.h`

The analysis provides result categories including:

| Result | Meaning |
|---|---|
| `SAFE` | No violation identified by the analysis |
| `USE_AFTER_FREE` | Use of deallocated memory |
| `DOUBLE_FREE` | Repeated deallocation |
| `POSSIBLE_UAF` | Potential use-after-free |
| `UNKNOWN` | Insufficient information for a conclusion |

Its current analysis operations include:

- Pointer analysis.
- Dereference analysis.
- Pointer usage analysis.
- Free operation analysis.
- Return operation analysis.
- Function call analysis.
- IR instruction analysis.

The UAF Analyzer uses Memory State information to determine the lifecycle of possible pointer targets.

The analysis is designed to distinguish confirmed violations from situations where available information is insufficient.

#### 7.6.2 Borrow Analysis

Location: `analyses/borrow/`

The Borrow subsystem provides infrastructure for representing borrowing relationships.

Its current Memory Model is located in:

```text
analyses/borrow/MemoryModel/
    state.h
```

Its primary structures include:

- `BorrowKind`
- `BorrowInfo`
- `borrowState`
- `state`

Borrow kinds include:

| Kind | Meaning |
|---|---|
| `SHARED` | Shared borrowing |
| `MUTABLE` | Mutable borrowing |

`BorrowInfo` represents:

- Borrowing variable.
- Target allocation.
- Borrow kind.
- Optional origin variable.

`borrowState` maintains borrowing information associated with variables.

The combined state structure contains both:

- Memory State.
- Borrow State.

This provides a foundation for analyzing relationships between pointers, allocations, and borrowing variables.

The broader borrow validation rules and complete integration remain under development.

### 7.7 Safetifier Architectural Boundaries

Safetifier is organized around reusable infrastructure and independent analyses.

The intended boundaries are:

- CFG represents control flow.
- Data Flow Analysis propagates program information.
- DataFlowSolver manages iterative analysis.
- Memory State represents allocation and pointer information.
- MemoryStateMerger combines information from different execution paths.
- Individual analyses evaluate specific safety properties.

Individual analyses should reuse the shared infrastructure instead of implementing their own unrelated control-flow and memory-state systems.

---

## 8. Backend Architecture

The Backend is a planned compiler subsystem.

Its responsibility is to transform intermediate representation into target-specific machine code.

Its intended responsibilities include:

- IR consumption.
- Instruction selection.
- Target-specific code generation.
- Register allocation.
- Machine-level output generation.
- Target architecture integration.

The Backend is designed to operate on IR rather than directly processing frontend AST structures.

This provides separation between source-language implementation and target-specific code generation.

**Current status:** Backend implementation is not present in the current compiler architecture.

---

## 9. Build System Architecture

TK-Language uses CMake as its build system.

The project uses modular CMake configuration, with individual compiler components maintaining their own `CMakeLists.txt` files.

### 9.1 Root Configuration

Location: `CMakeLists.txt`

The root CMake configuration is responsible for:

- Project configuration.
- C++20 standard configuration.
- Including compiler subdirectories.
- Shared include configuration.
- Test configuration.
- CTest integration.

The root configuration currently includes:

```cmake
add_subdirectory(compiler/tkc_frontend/lexer)
add_subdirectory(compiler/tkc_frontend/parser)
add_subdirectory(compiler/tkc_ir_middleend)
add_subdirectory(compiler/tkc_static_analysis/semantic)
add_subdirectory(compiler/tkc_static_analysis/safetifier)
add_subdirectory(compiler/tkc_frontend/common)
```

The root also defines `tkc_includes`, an interface library providing shared include directories.

### 9.2 Component Configuration

Individual compiler components define their own build targets and dependencies.

Current build targets include:

- `tkc_lexer`
- `tkc_file_source`
- `tkc_include_sourcre_get`
- `tkc_ir`
- `tkc_semantic`
- `tkc_safetifier`

The frontend also contains an aggregate `tkc_frontend` CMake configuration.

The root build currently includes its frontend components individually rather than adding the aggregate frontend directory.

### 9.3 Build Design Principles

The build architecture follows these principles:

- Component-specific source definitions remain close to their implementations.
- The root configuration coordinates the project-wide build.
- Shared include infrastructure is provided through an interface target.
- Dependencies between compiler targets are expressed through CMake linking.
- Tests are registered through CTest.

This organization is intended to keep compiler components independently maintainable.

---

## 10. Testing Architecture

Location: `tests/`

Tests are maintained separately from compiler implementation.

The project uses CTest for test registration and execution.

The current root configuration registers:

- Lexer tests.
- SourceLoader tests.

The SourceLoader tests use dedicated fixtures located in:

```text
tests/fixtures/source_loader/
```

### 10.1 Testing Responsibilities

Testing is intended to cover individual compiler components as their implementations mature.

Relevant testing areas include:

- Source loading.
- Lexical analysis.
- Parser behavior.
- AST construction.
- Semantic validation.
- Type System.
- IR construction.
- CFG construction.
- Data Flow Analysis.
- Memory State.
- Safetifier analyses.

### 10.2 Testing Principles

The testing architecture follows several principles:

- Tests should verify observable component behavior.
- Regression tests should accompany fixes to previously identified issues.
- Components should be testable independently wherever practical.
- Test fixtures should remain separate from production implementation.
- New functionality should receive appropriate test coverage.

The list of testing areas describes intended coverage, not a claim that every listed area currently has an implemented test suite.

---

## 11. Architectural Boundaries and Invariants

The following boundaries define the intended organization of TK-Language.

### 11.1 Frontend Independence

The Lexer is responsible for tokenization.

The Parser is responsible for syntactic analysis and AST construction.

SourceLoader manages source files and dependency expansion.

These components must not take over Semantic Analysis responsibilities.

### 11.2 AST and IR Separation

AST and IR represent different stages of program processing.

AST describes source-level syntax.

IR describes compiler-level operations.

Neither representation should be treated as a replacement for the other.

### 11.3 Semantic Analysis and Safetifier Separation

Semantic Analysis validates language rules, declarations, types, and scopes.

Safetifier analyzes control flow, memory state, pointer relationships, and safety properties.

Their responsibilities must remain separate.

### 11.4 IR as a Compiler Boundary

IR provides an intermediate representation independent of frontend implementation details.

Subsequent compiler infrastructure should consume IR rather than depend directly on Parser internals.

### 11.5 Shared Analysis Infrastructure

CFG, Data Flow Analysis, DataFlowSolver, Memory State, and MemoryStateMerger provide reusable infrastructure.

Individual safety analyses should build on these mechanisms instead of duplicating their responsibilities.

### 11.6 Explicit Ownership

Compiler components should define clear ownership of their data structures and resources.

Non-owning references must not outlive the objects they reference.

This is particularly important for CFG structures referencing IR functions.

### 11.7 Modular Build Configuration

Compiler components maintain their own build configuration.

The root CMake configuration coordinates the overall build rather than owning every component's internal source definitions.

### 11.8 Representation Independence

Source-level types, semantic types, and IR types serve different purposes.

Their representations should not become unnecessarily coupled.

Conversions between representations should be handled through clearly defined compiler operations.

---

## 12. Current Development Status

TK-Language is under active development.

The current repository contains implementations and foundations for the following areas:

| Component | Current Status |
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
| CFG | Implemented foundation |
| Data Flow Analysis | Implemented foundation |
| DataFlowSolver | Implemented foundation |
| Memory State | Implemented foundation |
| Memory State Merger | Implemented foundation |
| UAF Analysis | In development |
| Borrow Model | Initial infrastructure |
| Backend | Planned |
| Complete Compilation Pipeline | In development |

The presence of a component in the architecture does not necessarily indicate that its entire functionality or integration is complete.

The project is structured to allow these components to mature independently while maintaining clear interfaces and responsibilities.

---

## 13. Future Architectural Direction

The long-term architectural direction of TK-Language includes:

- Completing frontend and semantic integration.
- Establishing AST-to-IR lowering.
- Strengthening IR verification.
- Expanding CFG and Data Flow Analysis.
- Developing Safetifier analysis capabilities.
- Integrating borrowing-related safety rules.
- Developing resource analysis.
- Implementing target-specific code generation.
- Expanding unit and integration testing.

These are development directions rather than descriptions of existing functionality.

The architecture should evolve through explicit interfaces and well-defined component responsibilities instead of unnecessary structural changes.

---

**TK-Language — Toolchain Kit Initiative**

*Build the tools. Define the infrastructure. Shape the future.*