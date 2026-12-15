# Lama Virtual Machine

Итеративный интерпретатор байткода Lama на C++20,
реализованный для ДЗ2 по курсу «Виртуальные машины».

**Распространяемый код** хранится в файлах `.bc`, которые создаёт `lamac -b`.
Каждый файл описывает один модуль и содержит его инструкции, таблицу строк,
список импортов и список экспортируемых функций и глобальных переменных.

**Исполняемый код** — внутренний байткод, который ВМ строит в памяти перед
запуском. ВМ связывает модули, пересчитывает адреса переходов и проверяет
получившиеся функции. Это позволяет вынести часть работы из цикла интерпретации.
Например, имя `write` ВМ ищет при загрузке, а при каждом вызове обращается
к функции по её номеру в таблице.

Интерпретатор выполняет инструкции в одном цикле и использует два стека.
На **стеке значений** лежат аргументы, локальные переменные и промежуточные
результаты. На **стеке вызовов** — адреса возврата и границы кадров.
Так ВМ выполняет рекурсивные функции Lama без рекурсии в самом интерпретаторе.

## Производительность

[Sort.lama] строит список чисел от 10 000 до 1 и сортирует его пузырьком.
В коротком тесте меняется только длина списка. Ускорение рассчитано
относительно `lamac -i` на полном тесте.

| Интерпретатор | 1 000 элементов | 10 000 элементов | Ускорение |
| --- | ---: | ---: | ---: |
| **Наша ВМ** (C++20) | **0,613 с** | **54,13 с** | **8,92×** |
| `lamavm` · штатная ВМ (C) | 0,379 с | 32,24 с | 14,98× |
| `lamac -s` · стековый интерпретатор (OCaml) | 1,755 с | 169,74 с | 2,84× |
| `lamac -i` · интерпретатор AST (OCaml) | 3,925 с | 482,83 с | 1,00× |

В таблице указано время от старта процесса до завершения. Для 1 000 элементов
это медиана пяти запусков, для 10 000 — один запуск. Обе ВМ исполняли один
заранее собранный `.bc`. Время `lamac -i` и `-s` включает разбор исходника,
а у `-s` ещё и перевод в стековые инструкции.

Замер выполнен на Apple M3 Pro в Colima с Rosetta (Linux x86_64).
Использованы Clang 18.1.3 (`-O3`), OCaml 4.14.4, наша ВМ `0da9339` и Lama
`1b70e2f`. Обе ВМ используют один архив рантайма с правкой `munmap` из `256929d`.

<details>
<summary><strong>Как запустить ВМ и повторить замер</strong></summary>

Нужны Docker и VS Code с расширением Dev Containers. Откройте корень
репозитория и выполните `Dev Containers: Reopen in Container`.
При первом запуске [скрипт настройки](.devcontainer/setup.sh) загрузит
подмодуль Lama и соберёт компилятор. Все команды ниже запускайте в Bash
из корня проекта внутри контейнера.

**Запуск на примере факториала**

```bash
make run corpus/examples/11-recursion/Recursion.lama
make run-bc corpus/examples/11-recursion/Recursion.bc
```

Первая команда компилирует [пример](corpus/examples/11-recursion/Recursion.lama)
и сохраняет `.bc` рядом с исходником. Вторая использует готовый байткод.
Оба запуска выводят `1` и `24` на отдельных строках.

**Повторить сравнение**

В закреплённой версии Lama сборщик мусора передаёт в `munmap` размер кучи
в словах. Команды ниже переводят размер в байты во временной копии и собирают
обе ВМ с одним `runtime.a`. Подмодуль остаётся без изменений.

По умолчанию скрипт печатает медианы для короткого теста. Для полного
укажите `n=10000` и `runs=1`. На этой машине он занимает больше десяти минут.

```bash
(
  set -e
  n=1000
  runs=5
  d=$(mktemp -d)
  trap 'rm -rf -- "$d"' EXIT

  cp -R Lama/{runtime,virtual_machine} "$d"
  sed -Ei '/munmap\(/s/, ((old_)?heap\.size)\)/, WORDS_TO_BYTES(\1))/' "$d/runtime/gc.c"
  make -BC "$d/virtual_machine" CC=clang-18
  cmake -S lama-virtual-machine --preset clang18-release -B "$d/build" \
    -DBUILD_TESTING=OFF -DLAMA_RUNTIME_ARCHIVE="$d/virtual_machine/.vm-build/runtime/runtime.a"
  cmake --build "$d/build"

  sed "s/generate (10000)/generate ($n)/" Lama/performance/Sort.lama > "$d/Sort.lama"
  cd "$d"
  lamac -b Sort.lama
  python3 - "$runs" <<'PY'
import sys
from statistics import median
from subprocess import DEVNULL, run
from timeit import repeat

for cmd in ("lamac -i Sort.lama", "lamac -s Sort.lama",
            "./build/lama-virtual-machine Sort.bc", "./virtual_machine/lama.exe Sort.bc"):
    args = cmd.split()
    times = repeat(lambda: run(args, stdin=DEVNULL, check=True),
                   number=1, repeat=int(sys.argv[1]))
    print(cmd, f"{median(times):.3f} с", flush=True)
PY
)
```

</details>

## Архитектура

Синим показан путь от командной строки до цикла исполнения. У ВМ и дампера
общие загрузчик и декодер. Дампер выводит содержимое `.bc` без запуска программы.

```mermaid
flowchart TB
    subgraph launch["Запуск"]
        direction LR
        diagnostics -.-> cli --> runner[bytecode-runner]
    end
    subgraph read["Чтение распространяемого кода (.bc)"]
        direction LR
        io[binary-io] --> loader[bytecode-loader] --> dec[distribution-bytecode]
        fmt[bytecode-format] --> dec
        dec -.-> dump[bytecode-dumper]
    end
    subgraph prep["Подготовка исполняемого кода"]
        direction LR
        tr[bytecode-translator] -->|тела функций| verification -->|публикация| code
    end
    subgraph run["Исполнение"]
        direction LR
        execution --> stdlib --> runtime --> rt[Lama/runtime]
        execution --> runtime
    end
    launch --> read --> prep --> run
    classDef stage fill:transparent,stroke:#8c959f
    class launch,read,prep,run stage
    classDef default fill:#f6f8fa,stroke:#8c959f,color:#24292f
    classDef main fill:#ddf4ff,stroke:#218bff,color:#0a3069
    class cli,runner,loader,dec,tr,verification,code,execution main
```

### Запуск программы

- [`cli`](lama-virtual-machine/cli/) разбирает командную строку. Передаёт
  в `bytecode-runner` путь к главному модулю, каталоги поиска и аргументы
  программы. При ошибке выбирает обычный или подробный вывод.
- [`bytecode-runner`](lama-virtual-machine/bytecode-runner/) управляет запуском
  всей программы. Находит файлы по цепочке импортов, обнаруживает циклы
  и создаёт ВМ. После подготовки кода запускает каждую зависимость один раз,
  а затем передаёт управление главному модулю.
- [`diagnostics`](lama-virtual-machine/diagnostics/) объединяет сведения об ошибке
  от разных модулей ВМ. Например, если у зависимости повреждён заголовок,
  `bytecode-loader` укажет ошибку в файле, а `bytecode-runner` добавит цепочку
  импортов, которая привела к нему.

### Чтение распространяемого кода

- [`binary-io`](lama-virtual-machine/binary-io/) читает и записывает числа
  в массиве байтов. В `.bc` младший байт числа идёт первым, а для операндов
  исполняемого кода ВМ использует порядок байтов процессора.
- [`bytecode-format`](lama-virtual-machine/bytecode-format/) описывает, как
  в файле закодированы операции и их операнды. Например, у `CALL` цель вызова
  может быть смещением внутри модуля или ссылкой на имя внешней функции.
- [`bytecode-loader`](lama-virtual-machine/bytecode-loader/) читает один файл
  `.bc`. Проверяет заголовок и границы секций, разбирает строки, импорты
  и экспортируемые символы. Секцию кода сохраняет как последовательность байтов.
- [`distribution-bytecode`](lama-virtual-machine/distribution-bytecode/)
  разбирает эти байты по одной инструкции. По коду операции определяет,
  какие операнды прочитать, и возвращает позицию следующей инструкции.
- [`bytecode-dumper`](bytecode-dumper/README.md) — отдельная утилита для просмотра
  модуля. Печатает таблицы и инструкции с байтовыми смещениями. По ним удобно
  найти команду, на которую указала ВМ в сообщении об ошибке.

### Подготовка исполняемого кода

- [`bytecode-translator`](lama-virtual-machine/bytecode-translator/) находит
  определения функций и глобальных переменных, на которые ссылается модуль,
  и переводит инструкции во внутренний байткод. Например, для чтения аргумента
  (`LD_ARG`) и локальной переменной (`LD_LOC`) он выдаёт одну и ту же операцию
  `LD_FRAME` с заранее вычисленным смещением от начала кадра.
- [`verification`](lama-virtual-machine/verification/) проверяет подготовленные
  функции. В частности, переход должен вести на начало инструкции в том же
  теле, а число аргументов прямого вызова должно подходить вызываемой функции.
  После проверки модуль размещает код и делает функции доступными для вызова.
- [`code`](lama-virtual-machine/code/) хранит тела функций, таблицу их текущих
  версий, строковые литералы и связь инструкций с исходным `.bc`. Здесь же
  расположен реестр операций. В него можно добавить новую инструкцию
  и её обработчик во время работы ВМ, сохранив файловый формат Lama.

### Исполнение

- [`execution`](lama-virtual-machine/execution/) содержит цикл интерпретатора,
  обработчики инструкций и оба стека. На каждом шаге ВМ читает код операции
  и по нему выбирает обработчик из таблицы. Обработчик читает операнды
  и определяет, с какой инструкции продолжить исполнение.
- [`stdlib`](lama-virtual-machine/stdlib/) предоставляет встроенный модуль
  `Std`. Здесь имена вроде `write` и `printf` связаны с функциями, которые
  передают аргументы из ВМ в C. Здесь же регистрируется переменная `sysargs`.
- [`runtime`](lama-virtual-machine/runtime/) — интерфейс ВМ к рантайму Lama.
  Описывает представление чисел и ссылок, инициализирует кучу и сообщает
  сборщику мусора, где искать живые ссылки в стеке и глобальных переменных.
- [`Lama/runtime`][runtime] — сам рантайм на C из подмодуля Lama. Выделяет
  память для строк, массивов, замыканий и других объектов. При сборке мусора
  перемещает живые объекты и обновляет ссылки на них.

### Как выполняется вызов функции

В [примере с факториалом](corpus/examples/11-recursion/Recursion.lama)
выражению `write (factorial (4))` соответствуют три команды
из [дампа](corpus/examples/11-recursion/Recursion.bytecode.t).

```text
CONST 4
CALL  0x00000048 1
CALL  extern "write" 1
```

При загрузке ВМ находит `factorial` по смещению `0x48` в секции кода,
а `write` — по имени в `Std`. В исполняемом коде оба `CALL` содержат
идентификатор функции (`FunctionId`) и число аргументов.

При исполнении `CONST` кладёт на стек число 4. Первый `CALL` находит
по идентификатору тело `factorial`, сохраняет адрес возврата и переходит
к первой инструкции функции. Когда `factorial` возвращает 24, второй
`CALL` передаёт это значение нативной функции `write`.

Через таблицу функций можно [заменить реализацию](lama-virtual-machine/execution/tests/functions.cpp)
без переписывания мест вызова. Уже начатый вызов завершится на своей версии
кода, а следующий вызов по тому же `FunctionId` получит новую.

## Разработка

[Контейнер](.devcontainer/Dockerfile) содержит Clang 18, CMake 3.26+,
Ninja, `pkg-config` и `libffi-dev`. Формат `.bc` описан в [спецификации Lama][spec],
генерация инструкций — в [SM.ml].

### Сборка и тесты

| Команда | Что делает |
| --- | --- |
| `make lama` | Пересобирает и устанавливает Lama после изменения подмодуля. |
| `make tooling` | Обновляет `compile_commands.json` для clangd в `build/`. |
| `make lama-virtual-machine` / `make bytecode-dumper` | Собирает ВМ или дампер. |
| `make test` | Проверяет оба проекта, включая снимки вывода. |
| `make test-vm` / `make test-dumper` | Запускает тесты отдельного проекта. |
| `make test-lama-regressions` | Сверяет нашу ВМ с эталонами Lama в `regression/vm` и `stdlib/regression/vm`. |

После тестов проверьте отличия от [эталонов](corpus/).
Команда `make update-vm-goldens` обновляет `*.vm.t`,
`make update-dumper-goldens` — `*.bytecode.t`, `make update-goldens` — оба набора.

### Запуск и диагностика

```bash
./build/clang18/lama-virtual-machine/lama-virtual-machine --debug -I lib ./Main.bc one "two words"
```

- ВМ ищет файлы зависимостей `.bc` рядом с главным модулем, затем в каталогах
  `-I` по порядку. Каждая зависимость запускается один раз. Модуль `Std` встроен.
  Для `make run` положите интерфейсы `.i` файловых зависимостей рядом с исходником.
- В этом примере `sysargs` содержит три строки — `./Main.bc`, `one` и `two words`.
- При ошибке ВМ и дампер показывают номер строки из `LINE`, если рядом есть
  одноимённый `.lama`. Версия исходника не проверяется. Флаг `--debug`
  добавляет контекст и доступные смещения от начала файла, секции кода
  и исполняемого тела функции.

### Настройки сборки

- По умолчанию Make собирает в `build/clang18/`. Параметр `BUILD_DIR=out`
  меняет корневой каталог, `PRESET=clang18-release` включает оптимизации.
- `LAMA_RUNTIME_SOURCE_DIR` задаёт путь к исходникам и заголовкам рантайма
  (по умолчанию `Lama/runtime`). Можно передать готовый архив
  `LAMA_RUNTIME_ARCHIVE=/path/to/runtime.a` с [совместимым ABI](lama-virtual-machine/runtime/include/runtime/runtime_abi.hpp).
  Заголовки по-прежнему берутся из `LAMA_RUNTIME_SOURCE_DIR`.
- За размеры стеков и хранилищ отвечает [`kDefaultVmLimits`](lama-virtual-machine/bytecode-runner/src/run_bytecode.cpp).

[Sort.lama]: https://github.com/Malevrovich/Lama/blob/1b70e2f757204e1fb63567cdedd9e2628b4a1b90/performance/Sort.lama
[runtime]: https://github.com/Malevrovich/Lama/tree/1b70e2f757204e1fb63567cdedd9e2628b4a1b90/runtime
[spec]: https://github.com/Malevrovich/Lama/blob/1b70e2f757204e1fb63567cdedd9e2628b4a1b90/virtual_machine/SPEC.md
[SM.ml]: https://github.com/Malevrovich/Lama/blob/1b70e2f757204e1fb63567cdedd9e2628b4a1b90/src/SM.ml
