# TK-Language

TK-Language is a programming language and compiler developed as part of the Toolchain Kit Initiative (TKI).

The project aims to create a language with a powerful type system, explicit memory management, built-in safety analysis, resource control, and its own compilation infrastructure.

TK-Language is designed to become the foundation for future TKI tools and projects.

---

Current Implementation

The compiler is currently under active development. The following components have already been implemented or have an initial working foundation:

- Lexer — tokenization of source code.
- Parser — recursive descent parser that builds an Abstract Syntax Tree (AST).
- AST — internal representation of parsed source code.
- Semantic Analyzer — semantic validation and type checking.
- Type System — base types, pointers, and references.
- Memory Operations — initial support for "new" and "delete".
- Source Loading — handling of "inc" and "use", including recursive source loading.
- Safetifier Foundation — initial memory-state tracking for allocations and pointers.
- IRBuilder — initial intermediate representation infrastructure, including functions, basic blocks, values, instructions, and validation.

These components form the foundation for the next stages of compiler development.

---

Core Features & Planned Technologies

The following systems are part of the language's design and development roadmap. Some are still planned and should not be considered fully implemented.

1. Safetifier

Safetifier is a planned safety-analysis system built directly into TK-Language.

Its purpose is to analyze programs and detect potentially dangerous situations, including:

- Undefined Behaviour (UB).
- Memory leaks.
- Use-after-free.
- Dangling pointers.

The intended behavior is strict: if Safetifier detects an issue that violates its safety rules, compilation should be rejected.

The current implementation contains the foundational memory-state model, which tracks allocations and pointer states. The complete analysis system is still under development.

2. Limits

Limits is a planned system for controlling resource consumption at the function level.

It allows developers to define limits for specific resources through macros.

Supported limit units:

- "limitsb" — limits in bytes.
- "limitskb" — limits in kilobytes.
- "limitsmb" — limits in megabytes.
- "limits" — automatic unit selection.

The system is designed to select an appropriate unit automatically. For example, if a function consumes 256 KB of stack space and the configured limit is 512 KB, the system can use "limitskb".

Resource macros:

- "#heap" — controls heap usage.
- "#stack" — controls stack usage.
- "#recursion" — controls recursion depth.
- "#thread" — controls thread usage.

Example:
----

fn int add() {
    stat int a = 0;

    if(a < 500) {
        a++;
        add()
    }

    return a;
}

limits add() {
    #heap 0;
    #stack 256;
    #recursion 500;
}
----

The goal is to give developers direct control over resource consumption without requiring external monitoring systems.

3. Temp

Temp is a planned mechanism for controlling different stages of function compilation and execution through macros.

It introduces special phases:

- "#init" — function initialization.
- "#error_get" — handling errors received during compilation or other operations.
- "#end" — the end of function execution.

Example:
----

int add() {
    int x = 0;

    phase #init {
        x++
    }

    phase #end {
        return x;
    }
}
----

Temp is intended to provide additional control over function behavior and its lifecycle.

4. ODS — Object Data Structures

ODS (Object Data Structures) is a planned major component of TK-Language.

Its purpose is to introduce an alternative to traditional Object-Oriented Programming (OOP), focusing on distributing responsibilities between objects and creating data structures with a different organizational model.

Core concepts:

- "objs" — defines an object from which data structures can be created.
- "#One objs" — defines an object that allows only one data structure to be created.
- Object definitions can accept parameters.
- Objects can contain data and functions.

Example:
----

use tklib::ios;
use tklib::string;

objs terminal(string, fn void());

terminal shell(string input, fn void() run(string Input)) {
    fn void shell::run(string Input) {
        // code...
    }
}

#One objs user;

user MyUser {
    string password;
    string name;

    fn void UserUse(const string name, const string passwd) {
        // code...
    }
}

fn int main() {
    string inp;

    inputscan(inp);
    shell::run(inp);

    return 0;
}
----

ODS is intended to provide a different way of organizing program logic and data, with an emphasis on flexibility, safety, and efficient responsibility distribution.

---

Compiler Architecture

TK-Language follows a compiler pipeline built around several independent components:

1. Source Loading — loads source files and resolves dependencies.
2. Lexical Analysis — converts source code into tokens.
3. Parsing — constructs the AST.
4. Semantic Analysis — checks types and semantic correctness.
5. Safetifier — analyzes memory safety and other potential issues.
6. IR Generation — transforms the program into an intermediate representation.
7. Code Generation — planned backend stage for producing machine code.

The architecture is designed to allow individual components to evolve independently.

---

Bootstrapping & Self-Hosting

After the first compiler version is completed, TK-Language is planned to enter its bootstrapping stage.

The long-term goal is to progressively rewrite the compiler itself in TK-Language.

This process should eventually lead to a self-hosting compiler — a compiler capable of compiling its own source code.

Bootstrapping is an important milestone for the project and a step toward building an independent language ecosystem.

---

Roadmap

The development roadmap includes:

- Completing the compiler's core functionality.
- Expanding semantic analysis and type checking.
- Developing the Safetifier analysis system.
- Implementing the Limits mechanism.
- Developing Temp.
- Designing and implementing ODS.
- Expanding the intermediate representation.
- Implementing machine-code generation for x86_64 and ARM64.
- Developing the standard library.
- Reaching the first compiler release.
- Beginning bootstrapping and progressing toward self-hosting.

---

Technology Stack

- Language: C++20
- Build System: CMake
- Compiler: GCC / G++

---

Toolchain Kit Initiative

TK-Language is part of the Toolchain Kit Initiative (TKI) — an independent ecosystem of development tools, compilers, and libraries.

The initiative aims to develop tools that can work together while maintaining their own architecture and implementation.

---

License

TK-Language is distributed under the TKIPL 1.0 license.

See the "LICENSE" file for details.