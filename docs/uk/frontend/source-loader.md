# SourceLoader

**Мова:** Українська | [English](../../en/frontend/source-loader.md)

---

## 1. Вступ

**Розташування:** `compiler/tkc_frontend/common/source/source_loader.{hxx,cxx}`  
**Ціль CMake:** `tkc_include_sourcre_get` *(зверніть увагу на написання)*

`SourceLoader` зчитує вхідний файл TK, токенізує його через `lexer`, рекурсивно розгортає директиви `inc` та `use` у єдиний плоский потік токенів, виявляє циклічні залежності, обмежує максимальну глибину включень числом `256` і дедуплікує імпорти стандартної бібліотеки `use`.

## 2. Призначення та відповідальність

- Ізолювати роботу з файлами та розгортання директив від `parser`.
- Гарантувати, що `parser` отримує потік без директив, який завершується рівно одним `tokenType::eof`.
- Розв’язувати відносні шляхи `inc` відносно батьківського каталогу **файлу, що містить директиву**.
- Розв’язувати директиви `use tklib::<module>;` відносно кореневого каталогу стандартної бібліотеки для поточної платформи.

## 3. Архітектура

```mermaid
flowchart TD
    LOAD["load(entryFile)"] --> EXP["expandFile(path, includeStack, importedModules, output)"]
    EXP --> DEPTH{"includeStack.size() >= 256?"}
    DEPTH -- Так --> ERR1["throw runtime_error"]
    DEPTH -- Ні --> NORM["normalizePath(path)"]
    NORM --> CYC{"у includeStack?"}
    CYC -- Так --> ERR2["throw runtime_error (циклічна залежність)"]
    CYC -- Ні --> PUSH["push_back(absolutePath)"]
    PUSH --> READ["file::readFile() + lexer::mainlexer()"]
    READ --> LOOP{"Для кожного токена != eof"}
    LOOP -- INC --> INC["decodeStringLiteral() + ';'\nшлях відносно parent_path\nexpandFile() (БЕЗ дедуплікації)"]
    LOOP -- USE --> USE["resolveStandardLibrary() + ';'\nnormalizePath()\nякщо немає в importedModules:\n  expandFile(), потім insert"]
    LOOP -- Інше --> OUT["output.push_back(token)"]
    INC --> LOOP
    USE --> LOOP
    OUT --> LOOP
    LOOP -- Готово --> POP["pop_back(includeStack)"]
    POP --> EOF["додати один tokenType::eof (у load())"]
```

## 4. Внутрішня реалізація

### 4.1 Нормалізація шляхів (`normalizePath`)

```cpp
std::filesystem::weakly_canonical(std::filesystem::absolute(path))
```

Використання `weakly_canonical` нормалізує символічні посилання та сегменти `..` для виявлення циклів і дедуплікації навіть тоді, коли файл ще не існує (дозволяючи `file::readFile` кинути помилку відкриття).

### 4.2 Декодування рядкового літерала (`decodeStringLiteral`)

- Вимагає `literal.size() >= 2`, початок і кінець `'"'`.
- Розекрановує лише `\"` та `\\` усередині літерала; інші послідовності зі зворотним слешем копіюються буквально.
- Кидає `std::runtime_error("Include path cannot be empty")`, якщо результат порожній.

### 4.3 Корінь стандартної бібліотеки (`standardLibraryRoot`)

- **Windows (`#ifdef _WIN32`):**
  ```cpp
  return Path("C:\TKlang\tklib\stdlib");
  ```
  **Перевірений дефект:** зворотні слеші **не екрановані** у рядковому літералі (`\T`, `\t`, `\s`). `\t` перетворюється на символ табуляції, а `\T` і `\s` є некоректними/нестандартними escape-послідовностями.
- **Не-Windows (`#else`):** читає `std::getenv("HOME")`. Якщо значення нульове або порожнє, кидає `std::runtime_error("Cannot resolve HOME environment variable")`. Інакше повертає `Path(home) / ".TKlang" / "tklib" / "stdlib"`.

### 4.4 Алгоритм розв’язання `use` (`resolveStandardLibrary`)

1. Очікує `tokens[index].TokenType == tokenType::IDENTIFIER`.
2. У циклі читає `tokenType::scope` (`::`) та наступний `IDENTIFIER`.
3. Вимагає `components.size() == 2 && components[0] == "tklib"`.
4. Повертає `standardLibraryRoot() / (components[1] + ".tk")`.

*(Примітка: додається лише `.tk`, ніколи `.tkl`; вкладені простори імен на кшталт `tklib::a::b` відхиляються.)*

### 4.5 Виявлення циклів, ліміт глибини та безпека щодо винятків

```text
function expandFile(path, includeStack, importedModules, output):
    if |includeStack| >= 256: throw Maximum include depth exceeded
    abs = normalizePath(path)
    if abs in includeStack: throw Circular dependency detected
    includeStack.push_back(abs)
    try:
        tokens = lexer().mainlexer(file().readFile(abs))
        iterate tokens until eof:
            INC:  parse STRING_LITERAL ';', expand target (без дедуплікації)
            USE:  parse tklib::name ';', normalize target,
                  if target not in importedModules:
                      expandFile(target, ...)
                      importedModules.insert(target)   // лише після успіху
            else: output.push_back(token)
    catch (...):
        includeStack.pop_back()
        rethrow
    includeStack.pop_back()
```

**Важливі інваріанти:**
- Директиви `inc` **ніколи** не дедуплікуються: повторне включення файлу двічі розгортає його токени (що перевіряється в `tests/test_source_loader.cxx`).
- Директиви `use` додаються до `importedModules` **лише після** успішного завершення `expandFile`, щоб збій не пошкодив стан.
- Внутрішні токени `eof` відкидаються; `load()` додає рівно один `{tokenType::eof, ""}` у кінці.
- **Складність:** для глибини включень $d$ перевірка циклів через `std::find` у `includeStack` коштує $O(d)$ на кожне включення ($d \le 256$), а пошук у `importedModules` — у середньому $O(1)$ через `std::unordered_set<Path>`.

## 5. Публічний API та інтерфейси

| Символ | Видимість | Сигнатура |
|---|---|---|
| `SourceLoader::MAX_INCLUDE_DEPTH` | Private | `static constexpr size_t MAX_INCLUDE_DEPTH = 256` |
| `SourceLoader::load` | Public | `std::vector<token> load(const Path& entryFile)` |

## 6. Приклади та сценарії використання

```cpp
SourceLoader loader;
std::vector<token> stream = loader.load("tests/fixtures/source_loader/main.tk");
```

Підтримуваний синтаксис директив:
- `inc "parts/one.tk";`
- `inc "sub/file.tkl";`
- `use tklib::ios;`

## 7. Обмеження

- **Неекранований шлях Windows:** `Path("C:\TKlang\tklib\stdlib")` у `standardLibraryRoot()` містить неекрановані зворотні слеші (`\t` стає табуляцією).
- **Фіксований двокомпонентний шлях `use`:** приймається лише `tklib::<name>`, що перетворюється на `<root>/<name>.tk`; `.tkl`-бібліотеки та глибші простори імен відхиляються.
- **Невідповідність коментаря:** коментар у коді згадує `binaries/ios.tk`, але реалізація додає `<name>.tk` безпосередньо до `stdlib`.
- **Відсутній явний `#include <functional>` для `std::hash<std::filesystem::path>`:** на старіших реалізаціях стандартної бібліотеки `std::unordered_set<std::filesystem::path>` може потребувати уваги, хоча C++20 libstdc++/libc++ зазвичай надають цю спеціалізацію.
- **Немає дедуплікації `inc`** або механізму include-guards.
- **Немає збереження позиції у файлі** для розгорнутих файлів.
- **Опечатка в назві цілі CMake:** бібліотека називається `tkc_include_sourcre_get`.

---

**Пов’язані матеріали:** [Індекс фронтенду](index.md) · [Спільна інфраструктура та SourceLocation](common-and-source-location.md) · [Лексер](lexer.md) · [Тестування](../development/testing.md) · [Перевірені проблеми](../development/verified-issues.md)
