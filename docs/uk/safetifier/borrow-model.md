# Модель позичання (заготовка)

**Мова:** Українська | [English](../../en/safetifier/borrow-model.md)

---

## 1. Вступ

**Розташування:** `compiler/tkc_static_analysis/safetifier/borrow/MemoryModel/state.h`  
**Статус збирання:** **не** додано до жодної цілі `CMakeLists.txt`.

Цей заголовковий файл визначає мінімальні структури даних для майбутнього моделювання спільного та змінюваного позичання поруч із `MemoryState`. Алгоритми, функції переходу, правила злиття або діагностичні перевірки відсутні.

## 2. Призначення та відповідальність

Надати базові типи, що пов’язують `VariableId` позичальника з цільовим `AllocationId`, видом позичання (`SHARED` або `MUTABLE`) та опціональним `origin`.

## 3. Архітектура

```mermaid
classDiagram
    class state {
        +MemoryState Memory
        +borrowState borrow
    }
    class borrowState {
        +unordered_map~VariableId, BorrowInfo~ borrows
    }
    class BorrowInfo {
        +VariableId borrower
        +AllocationId target
        +BorrowKind kind
        +optional~VariableId~ origin
    }
    state *-- MemoryState
    state *-- borrowState
    borrowState *-- BorrowInfo
```

## 4. Внутрішня реалізація

```cpp
enum class BorrowKind { SHARED, MUTABLE };

struct BorrowInfo {
    VariableId borrower;
    AllocationId target;
    BorrowKind kind = BorrowKind::SHARED;
    std::optional<VariableId> origin;
};

struct borrowState {
    std::unordered_map<VariableId, BorrowInfo> borrows;
};

struct state {
    MemoryState Memory;
    borrowState borrow;
};
```

Згідно з коментарем у файлі, поле `origin` призначене для збереження ID головної змінної у разі `BorrowKind::MUTABLE`.

## 5. Публічний API та інтерфейси

Існують лише зазначені структури та перелік. Методи, `.cpp`/`.cxx` файли та споживачі в репозиторії відсутні.

## 6. Приклади та сценарії використання

Готового проходу borrow-аналізу наразі не існує.

## 7. Обмеження

- **Лише заголовкова заготовка:** не компілюється, не тестується і не згадується в `sair/`, `state/`, `semantic/` або `include/sair.hxx`.
- **Одне позичання на змінну:** `std::unordered_map<VariableId, BorrowInfo>` зберігає не більше одного `BorrowInfo` на `borrower`.
- **Немає правил перевірки:** відсутня перевірка ексклюзивності, часу життя та злиття станів позичання.

---

**Пов’язані матеріали:** [Індекс Safetifier](index.md) · [Модель стану пам’яті](memory-state.md) · [Злиття станів пам’яті](memory-state-merging.md)
