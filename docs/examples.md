# TK-Language — Examples and Language Concepts

This document demonstrates the syntax and core concepts of TK-Language through code examples and explanations.

TK-Language uses a C/C++-inspired syntax while introducing its own constructs for memory management, static analysis, resource control, and data organization.

---

## 1. Basic Syntax

### Functions

Functions are declared using the `fn` keyword, followed by the return type, function name, parameters, and body.

```cpp
fn int add(int a, int b) {
    return a + b;
}
```

- `fn` — declares a function.
- `int` — return type.
- `add` — function name.
- `int a, int b` — typed parameters.
- `return` — returns a value.

### Variables

Variables use explicit types.

```cpp
int number = 42;
float temperature = 36.6;
char symbol = 'A';
bool enabled = true;
```

Constant variables can be declared using `const`.

```cpp
const int MAX_VALUE = 100;
```

### Control Flow

TK-Language provides familiar control-flow constructs.

**Conditional statements:**

```cpp
if (number > 10) {
    number = number - 1;
} else {
    number = number + 1;
}
```

**While loop:**

```cpp
while (number > 0) {
    number = number - 1;
}
```

**For loop:**

```cpp
for (int i = 0; i < 10; i = i + 1) {
    number = number + i;
}
```

### Pointers

Pointer types are expressed using the `ptr` keyword.

```cpp
int value = 42;
ptr int pointer = &value;
```

TK-Language also supports pointer dereferencing.

```cpp
pointer* = 100;
```

The postfix `*` operator is used to access the value referenced by a pointer.

### References

References are expressed using the `&` suffix.

```cpp
int value = 10;
int& reference = value;
```

Mutable references use the `mut` modifier.

```cpp
mut int& reference = value;
```

A mutable reference allows modification of the variable it references.

---

## 2. Memory Management

TK-Language provides explicit memory-management constructs.

### Dynamic Allocation

The `new` keyword performs dynamic memory allocation.

```cpp
new int value = 42;
```

The allocated object is initialized with the provided value, and its address is stored in the declared pointer variable.

### Deallocation

The `delete` keyword releases dynamically allocated memory.

```cpp
delete value;
```

Explicit allocation and deallocation provide direct control over dynamically managed objects.

---

## 3. Source Loading

TK-Language uses a dedicated `SourceLoader` component to process source files before parsing.

It supports two types of file directives:

- `inc` — includes another source file. Relative paths are resolved relative to the file containing the directive.
- `use` — imports a module from the TK standard-library directory (`tklstdlib`).

The SourceLoader recursively processes included files, lexes their contents, expands directives, and combines the resulting tokens into one stream.

Repeated standard-library imports are deduplicated after successful loading. Ordinary file inclusions do not use the same deduplication mechanism.

---

## 4. Safetifier

<sup>**Status: In development**</sup>

Safetifier is TK-Language's static analysis subsystem, designed to identify unsafe memory operations and other potentially invalid program behavior before execution.

Its intended responsibilities include detecting:

- Undefined Behaviour (UB).
- Memory leaks.
- Use-after-free (UAF).
- Dangling pointers.
- Invalid memory operations.

### Memory State

Safetifier uses an abstract memory model to track allocations and pointer states.

Allocation states:

| State | Meaning |
|---|---|
| `LIVE` | Allocation is still active. |
| `FREED` | Allocation has been released. |
| `MAYBE_FREED` | Allocation may have been released on some execution paths. |
| `ESCAPED` | Allocation has escaped the current analysis scope. |
| `UNKNOWN` | Allocation state cannot be determined. |

Pointer states:

| State | Meaning |
|---|---|
| `NULLPTR` | Pointer is null. |
| `VALID` | Pointer refers to a valid allocation. |
| `DANGLING` | Pointer refers to released memory. |
| `UNKNOWN` | Pointer validity cannot be determined. |

### Analysis Architecture

Safetifier is organized around several cooperating components:

- **Memory State** — stores abstract allocation and pointer information.
- **Memory State Merger** — combines states from different execution paths.
- **CFG Analysis** — represents control flow through basic blocks.
- **Data Flow Analysis** — propagates memory information throughout the control-flow graph.
- **UAF Analyzer** — classifies operations involving potentially released memory.
- **Borrow Analysis** — provides infrastructure for analyzing borrowing relationships.

The goal is to make memory-safety verification an integral part of compilation rather than relying exclusively on runtime checks.

---

## 5. Limits

<sup>**Status: Planned**</sup>

Limits is a resource-control mechanism designed to define restrictions on individual functions.

It introduces resource-specific macros that describe the maximum allowed consumption.

### Resource Units

| Unit | Meaning |
|---|---|
| `limitsb` | Bytes |
| `limitskb` | Kilobytes |
| `limitsmb` | Megabytes |
| `limits` | Automatic unit selection |

### Resource Macros

| Macro | Purpose |
|---|---|
| `#heap` | Restricts heap consumption. |
| `#stack` | Restricts stack consumption. |
| `#recursion` | Restricts recursion depth. |
| `#thread` | Restricts thread usage. |

### Example

```cpp
fn int add() {
    stat int a = 0;

    if (a < 500) {
        a += 1;
        add();
    }

    return a;
}

limits add() {
    #heap 0;
    #stack 256;
    #recursion 500;
}
```

In this example, the function is given resource restrictions:

- Heap consumption is restricted to zero.
- Stack consumption is restricted to 256 units.
- Recursion depth is restricted to 500.

The intended purpose of Limits is to make resource budgets explicit and enable compile-time verification whenever resource usage can be determined statically.

---

## 6. Temp

<sup>**Status: Planned**</sup>

Temp is designed to introduce phase-oriented behavior into function definitions.

It uses special phase macros to describe different stages of function execution and related processing.

### Phase Macros

| Macro | Purpose |
|---|---|
| `#init` | Initialization phase. |
| `#error_get` | Error-handling mechanism. |
| `#end` | Final execution phase. |

### Example

```cpp
int add() {
    int x = 0;

    phase #init {
        x = x + 1;
    }

    phase #end {
        return x;
    }
}
```

In this example:

- `#init` describes initialization behavior.
- `#end` describes the final phase of function execution.
- `#error_get` is intended to provide a mechanism for handling received errors.

Temp aims to provide structured control over function phases and their associated behavior.

---

## 7. ODS — Object Data Structures

<sup>**Status: Planned**</sup>

ODS (Object Data Structures) is an alternative approach to organizing data and responsibilities.

Rather than directly reproducing traditional class-based OOP, ODS introduces its own object-definition model.

### Core Constructs

**`objs`**

Defines an object from which data structures can be created.

**`#One objs`**

Defines an object that allows only one data structure to be created from its definition.

ODS objects can receive parameters describing types and function signatures.

### Example

```cpp
use tklib::ios;
use tklib::string;

objs terminal(string, fn void());

terminal shell(string input, fn void() run(string Input)) {
    fn void shell::run(string Input) {
        // implementation
    }
}

#One objs user;

user MyUser {
    string password;
    string name;

    fn void UserUse(const string name, const string passwd) {
        // implementation
    }
}
```

ODS is intended to provide:

- An alternative to conventional OOP.
- Flexible object definitions.
- Parameterized object declarations.
- A mechanism for unique object structures.
- A different approach to distributing responsibilities between objects.

---

## 8. Design Philosophy

TK-Language is built around several central ideas:

1. **Static safety analysis** — detect potentially unsafe behavior before execution.
2. **Explicit memory management** — provide direct control over dynamically allocated memory.
3. **Resource control** — define resource restrictions as part of the language design.
4. **Modular compilation** — separate compiler responsibilities into independent components.
5. **Independent infrastructure** — develop a dedicated toolchain rather than merely acting as a syntax layer over another compiler.

These concepts form the foundation of TK-Language's long-term direction.