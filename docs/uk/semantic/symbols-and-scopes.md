# Символи та області видимості

**Мова:** Українська | [English](../../en/semantic/symbols-and-scopes.md)

---

## 1. Вступ

**Розташування:** `compiler/tkc_static_analysis/semantic/symbol/symbol.{hxx,cxx}` та `symboltable/smbtable.hxx`, `symboltable/smb.cxx`  
**Ціль CMake:** `tkc_semantic`

Цей модуль зберігає оголошені змінні, параметри й функції у вкладених лексичних областях видимості та відстежує `referentScopeDepth` для перевірки часу життя посилань.

## 2. Призначення та відповідальність

- Представляти змінні, функції та параметри через `struct symbol`.
- Підтримувати стек лексичних областей (`smbTable::scopes`), починаючи з глобальної на глибині `0`.
- Забороняти повторне оголошення в тій самій області, дозволяючи затінення зовнішніх областей.
- Зберігати `referentScopeDepth` уздовж ланцюжків посилань.

## 3. Архітектура

```mermaid
flowchart TD
    S0["scopes[0] — Глобальна область (depth = 0)\nфункції, глобальні змінні"]
    S1["scopes[1] — Область функції (depth = 1)\nпараметри, локальні змінні"]
    S2["scopes[2] — Вкладений блок / цикл for (depth = 2)"]
    S2 --> S1 --> S0
```

`lookup(name)` шукає у `scopes` у зворотному порядку (`rbegin()` → `rend()`), повертаючи найближче збігання. `lookupcurrent(name)` перевіряє лише `scopes.back()`.

## 4. Внутрішня реалізація

### 4.1 `symbol` (`symbol/symbol.hxx`)

| Поле | Тип | Призначення |
|---|---|---|
| `name` | `std::string` | Ідентифікатор |
| `kind` | `symbolKind` | `VARIABLE`, `FUNCTION` або `PARAMETER` |
| `type` | `Type` | Тип змінної/параметра або **тип повернення** для `FUNCTION` |
| `parameterTypes` | `std::vector<Type>` | Упорядковані типи параметрів (лише для функцій) |
| `isconst` | `bool` | `true` для `const`-оголошень змінних |
| `scopeDepth` | `unsigned long` | Автоматично встановлюється в `smbTable::declare()` як `scopes.size() - 1` |
| `referentScopeDepth` | `unsigned long` | Для не-посилань: дорівнює `scopeDepth`. Для посилань: зберігається значення від викликача, щоб псевдоніми успадковували глибину первинної цілі |

Існують два конструктори:
- `symbol(name, kind, type, isConst = false)` — для змінних і параметрів.
- `symbol(name, returnType, parameterTypes)` — встановлює `kind = symbolKind::FUNCTION` і переміщує `parameterTypes`.

### 4.2 `smbTable` (`symboltable/smbtable.hxx`, `smb.cxx`)

| Метод | Поведінка |
|---|---|
| `smbTable()` | Додає початкову глобальну область (`scopes.emplace_back()`) |
| `enterscope()` | Додає порожню `std::unordered_map<std::string, symbol>` |
| `exitscope()` | Знімає внутрішню область **лише якщо** `scopes.size() > 1` (глобальну не видаляє) |
| `declare(const symbol&)` | Копіює `sym`, задає `stored.scopeDepth = scopes.size() - 1`, копіює `scopeDepth` у `referentScopeDepth` якщо `!stored.type.isRef`, і вставляє через `emplace` у `scopes.back()`. Повертає `false` при дублікаті чи порожньому `scopes` |
| `lookup(const std::string&)` | Зворотний обхід `scopes`; повертає `symbol*` або `nullptr` |
| `lookupcurrent(const std::string&)` | Пошук лише у `scopes.back()`; повертає `symbol*` або `nullptr` |
| `currentScopeDepth() const` | Повертає `scopes.empty() ? 0 : scopes.size() - 1` |

### 4.3 Інваріант часу життя вказівників

`lookup()` і `lookupcurrent()` повертають сирі вказівники всередину вузлів `std::unordered_map`. Вставки (включно з рехешуванням) не інвалідують ці вказівники, **але** `exitscope()` знищує відповідну хеш-мапу та робить їх висячими.

### 4.4 Складність

- `declare` / `lookupcurrent`: у середньому $O(1)$.
- `lookup`: у середньому $O(d)$, де $d$ — поточна глибина вкладеності.

## 5. Публічний API та інтерфейси

- `enum class symbolKind { VARIABLE, FUNCTION, PARAMETER }`
- `struct symbol`
- `class smbTable`

## 6. Приклади та сценарії використання

```cpp
smbTable table;                        // depth = 0
table.declare(symbol("g", symbolKind::VARIABLE, Type{typekind::INTEGER}));
table.enterscope();                    // depth = 1
symbol* found = table.lookup("g");     // символ із глибини 0
symbol* local = table.lookupcurrent("g"); // nullptr (немає на глибині 1)
table.exitscope();                     // повернення на глибину 0
```

## 7. Обмеження

- **Помилка регістру `#include`:** `symbol.hxx` містить `#include "../Type/type.hxx"` (велика `T` замість `type/`).
- **Немає перевантаження функцій:** функції індексуються лише за `name` у тому самому просторі імен, що й змінні.
- **Немає збереження позиції оголошення.**
- **Немає `const` для `parameterTypes` чи типів повернення.**
- **Тихе ігнорування при зайвому `exitscope()`** на глобальному рівні.

---

**Пов’язані матеріали:** [Індекс семантики](index.md) · [Система типів](type-system.md) · [Семантичний аналізатор](analyzer.md) · [Інструкції та змінні](statements-and-variables.md)
