# Changelog

All notable changes to TK-Language are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).

## [Unreleased]

### Added
- Added `previous()` to the Lexer to retrieve the most recently emitted token.
- Added `check_previous()` overloads for checking the previous token by `tokenType` or lexeme.
- Added dedicated tests for `SourceLocation`, covering coordinate handling and saved positions.
- Added Use-After-Free (UAF) Analyzer tests.
- Started implementing the Memory Leak Analyzer, including its result types and analysis interface.
- Added the initial Global Object Register (GOR) interface for associating compiler objects with their `SourceLocation`.

### Changed
- Refined the Safetifier structure and its internal organization.
- Updated the Global Object Register implementation to use the `gor` namespace and `GOR` interface.
- Updated UAF analysis result handling with a dedicated `uaf_results` type.
- Improved CFG worklist implementation by removing duplicate method definitions.
- Updated compiler documentation to reflect the current implementation and subsystem organization.

### Fixed
- Fixed issues in the Global Object Register implementation.
- Removed duplicate implementations of CFG worklist methods.

