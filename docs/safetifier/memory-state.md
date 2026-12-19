# Memory state model / Модель стану пам'яті

## English

`MemoryState` is the abstract state used by Safetifier's dataflow code. It maps allocation IDs to `AllocationInfo` and variable IDs to `PointerInfo`, and maintains `nextAllocationId`. It models facts for static analysis; it is not a runtime allocator or a source-language variable table.

Implementation: `compiler/tkc_static_analysis/safetifier/state/memory_state.h`, `compiler/tkc_static_analysis/safetifier/state/src/allocation.cxx`, `pointer.cpp`, and `memory_state_merging.cpp`.

### Allocation records

`createAllocation()` allocates a monotonically increasing ID and inserts a live heap allocation. `AllocationInfo` records ID, state, owner ID, and whether it is heap allocated. States are `LIVE`, `FREED`, `MAYBE_FREED`, `ESCAPED`, and `UNKNOWN`.

`freeAllocation(id)` returns a `FreeResult`: live heap allocations transition to `FREED` and clear owner; a freed allocation returns `DOUBLE_FREE`; maybe-freed returns `MAYBE_FREED`; missing IDs return `UNKNOWN_ALLOCATION`; non-heap IDs return `NOT_HEAP`; escaped or otherwise unresolved states return `UNKNOWN_STATE`.

### Pointer records

`PointerInfo` stores a pointer state, a set of possible allocation targets, and `mayBeNull`. `bindPointer()` binds to an existing allocation, `copyPointer()` copies the complete pointer facts, and `setNullPointer()` records a null pointer. Missing pointers resolve as `UNKNOWN`.

`getPointerState()` derives a state from the pointer facts and target allocation states. A pointer is `VALID` when it has live targets and cannot be null, `DANGLING` when all known targets are freed, and `UNKNOWN` for missing targets, mixed live/freed targets, escaped or maybe-freed allocations, or possible nullness. A pointer explicitly set null is `NULLPTR`.

### State joins

`MemoryStateMerger` combines snapshots at control-flow joins. The CFG documentation describes the exact merge rules and current one-sided-value behavior. The model and transfer functions are still partial, so an `UNKNOWN` result means the analysis lacks enough information; it is not proof that a pointer is safe.

## Українською

`MemoryState` — абстрактний стан, який використовує dataflow-код Safetifier. Він зіставляє ID алокацій із `AllocationInfo`, ID змінних із `PointerInfo` і зберігає лічильник `nextAllocationId`. Це модель фактів для статичного аналізу, а не runtime-алокатор чи таблиця змінних мови.

Реалізація: `compiler/tkc_static_analysis/safetifier/state/memory_state.h`, `allocation.cxx`, `pointer.cpp` і `memory_state_merging.cpp`.

### Записи алокацій

`createAllocation()` створює монотонно зростаючий ID і запис живої heap-алокації. `AllocationInfo` зберігає ID, стан, ID власника та ознаку heap-алокації. Стани: `LIVE`, `FREED`, `MAYBE_FREED`, `ESCAPED` і `UNKNOWN`.

`freeAllocation(id)` повертає `FreeResult`: жива heap-алокація переходить у `FREED` і втрачає власника; повторне звільнення повертає `DOUBLE_FREE`; стан maybe-freed — `MAYBE_FREED`; відсутній ID — `UNKNOWN_ALLOCATION`; неheap-алокація — `NOT_HEAP`; escaped чи нерозв'язаний стан — `UNKNOWN_STATE`.

### Записи вказівників

`PointerInfo` зберігає стан вказівника, множину можливих цільових алокацій і ознаку `mayBeNull`. `bindPointer()` прив'язує його до наявної алокації, `copyPointer()` копіює всі факти, а `setNullPointer()` записує нульовий вказівник. Відсутній запис вказівника дає стан `UNKNOWN`.

`getPointerState()` виводить стан із фактів про вказівник та цільові алокації. Стан `VALID` означає, що є живі цілі й вказівник не може бути null; `DANGLING` означає, що всі відомі цілі звільнені; `UNKNOWN` повертається для відсутніх цілей, суміші живих і звільнених цілей, escaped/maybe-freed алокацій або можливої null-цілі. Явно встановлений null має стан `NULLPTR`.

### Об'єднання станів

`MemoryStateMerger` об'єднує знімки на точках злиття потоку керування. Точні правила й поточна поведінка значень, наявних лише з одного боку, описані в документації CFG. Модель і transfer-функції ще часткові, тому `UNKNOWN` означає брак інформації в аналізі, а не доказ безпеки вказівника.
