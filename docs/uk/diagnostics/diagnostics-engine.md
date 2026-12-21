# Двигун діагностики

**Мова:** Українська | [English](../../en/diagnostics/diagnostics-engine.md)

---

## 1. Вступ

**Розташування:** `compiler/tkc_diagnostics/{diagnostic_types.hxx, diagnostics_definitions.hxx, src/diagnostic_code_generator.cxx}`  
**Ціль CMake:** `tkc_diagnostic`

Цей компонент визначає типи метаданих діагностики компілятора та генерує випадкові 6-символьні буквено-цифрові коди.

## 2. Призначення та відповідальність

- Перелічити підсистеми компілятора та рівні серйозності повідомлень.
- Об’єднати `(subsystem, level, SourceLocation)` у `diagnostic_info`.
- Генерувати коди діагностики з алфавіту `[0-9A-Z]`.

## 3. Архітектура

`tkc_diagnostics` залежить від `compiler/tkc_frontend/common/sourcepos.hxx` (`SourceLocation`). Жодна інша підсистема не підключає `tkc_diagnostics`.

## 4. Внутрішня реалізація

### 4.1 Таксономія (`diagnostic_types.hxx`)

```cpp
enum class subsystem {
    lexer,
    parser,
    semantic,
    safetifier,
    limits, // запланована можливість
    source_loader,
    linker
};

enum class level {
    error,
    warning,
    help,
    internal,
    fatal
};
```

*(Примітка: `ir`/`middleend` і `sair` відсутні в `enum class subsystem`; `limits` і `linker` — заплановані компоненти.)*

### 4.2 Типи даних (`diagnostics_definitions.hxx`)

```cpp
class diagnostic_code_gen {
public:
    std::string generate_code();
};

static std::vector<std::string> diagnostic_codes;

struct diagnostic_info {
    subsystem subsystem;
    level level;
    SourceLocation location;
};
using diagnostic = diagnostic_info;

struct diagnostics {
    diagnostic throw_diagnostic(diagnostic diagnostic);
};
```

**Перевірені дефекти компіляції та дизайну:**
1. **`SourceLocation` некопійований і має приватний конструктор:** включення `SourceLocation location;` за значенням у `diagnostic_info` унеможливлює створення, копіювання та передачу `diagnostic` за значенням у `throw_diagnostic(diagnostic)`.
2. **`static std::vector<std::string> diagnostic_codes;` у заголовку:** створює окрему копію вектора у **кожній** одиниці трансляції, порушуючи глобальну унікальність кодів.
3. **`diagnostics::throw_diagnostic` оголошено, але не визначено.**
4. **Відсутній `return` при колізії в `diagnostic_code_gen::generate_code()`:**
   ```cpp
   if (find == diagnostic_codes.end()) {
       diagnostic_codes.push_back(code);
   } else {
       diagnostic_code_gen::generate_code(); // результат ігнорується!
   }
   return code; // повертає код із КОЛІЗІЄЮ!
   ```
5. **Дрібні зауваження:** `code.reserve(12)` резервує 12 байтів для 6 символів; `chars.size() - 1` спричиняє попередження `-Wconversion` (звуження `size_t` до `int`).
6. **Недетерміновані випадкові коди:** через `std::random_device` + `std::mt19937` коди не є стабільними ідентифікаторами помилок між запусками.

## 5. Публічний API та інтерфейси

- `enum class subsystem`
- `enum class level`
- `class diagnostic_code_gen` (`std::string generate_code()`)
- `struct diagnostic_info` / `using diagnostic = diagnostic_info;`
- `struct diagnostics` (`diagnostic throw_diagnostic(diagnostic)` — **не визначено**)

## 6. Приклади та сценарії використання

Через некопійованість `SourceLocation` і неініціалізований `spos` структури `diagnostic_info` і `throw_diagnostic` наразі не можна створити чи викликати. Реалізовано лише тіло `diagnostic_code_gen::generate_code()`.

## 7. Обмеження

- **Неможливо інстанціювати/передавати `diagnostic_info`** через поле `SourceLocation` за значенням.
- **Дефект колізії** у `diagnostic_code_gen::generate_code()`.
- **Окремий `static`-вектор на кожну одиницю трансляції** в заголовку.
- **Відсутня реалізація** `diagnostics::throw_diagnostic`.
- **Немає тексту повідомлення, підказок, діапазонів чи форматування.**
- **Нульова інтеграція** з іншими підсистемами компілятора.

---

**Пов’язані матеріали:** [Індекс діагностики](index.md) · [Спільна інфраструктура та SourceLocation](../frontend/common-and-source-location.md) · [Перевірені проблеми](../development/verified-issues.md)
