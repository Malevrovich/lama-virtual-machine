# Lama Virtual Machine

ДЗ2 по курсу «Виртуальные машины». Разработка в VS Code Dev Container:
Linux x86_64, Clang 18, C++20, CMake 3.26+.

Откройте папку через `Dev Containers: Reopen in Container`.
При первом запуске автоматически собирается Lama и настраивается clangd.
В CMake Tools можно выбрать проект `bytecode-dumper` или `lama-virtual-machine`
и пресет `Lama Devcontainer Clang 18`.

## Цели Make

Команды из корня проекта.

| Команда | Действие |
| --- | --- |
| `make lama` | Собрать и установить Lama |
| `make tooling` | Обновить `compile_commands.json` для Lama и обоих CMake-проектов |
| `make bytecode-dumper` | Собрать [дампер](bytecode-dumper/README.md) |
| `make lama-virtual-machine` | Собрать ВМ в `build/clang18/lama-virtual-machine/` |
| `make run path/to/Main.lama` | Скомпилировать исходник через `lamac -b` и выполнить его на ВМ |
| `make run-bc path/to/Main.bc` | Собрать ВМ и выполнить готовый байткод |
| `make test-vm` | Собрать ВМ и запустить её тесты, включая `vm-golden` |
| `make test-lama-regressions` | Запустить штатные байткодные регрессии из подмодуля `Lama/` с нашей ВМ |
| `make test-dumper` | Собрать дампер и запустить его тесты |
| `make test` | Запустить оба набора тестов, включая [снимки вывода](corpus/) |
| `make update-vm-goldens` | Принять изменения снимков ВМ из последнего прогона |
| `make update-dumper-goldens` | Принять изменения снимков дампера из последнего прогона |
| `make update-goldens` | Принять изменения снимков ВМ и дампера |

`make tooling` обновляет базы clangd в стандартном каталоге `build/`.

`vm-golden` запускает локальный корпус. Снимки `*.vm.t` лежат рядом с исходниками
и готовыми `.bc`. Чтобы принять изменения после проверки вывода, выполните
`make update-vm-goldens`.

`make test-lama-regressions` запускает Dune Cram в `Lama/` для `regression/vm`
и `stdlib/regression/vm`. Подмена ВМ действует в отдельном каталоге сборки.
Тесты сравнивают наши результаты со штатными снимками Lama.

Чтобы выполнить байткод, передайте путь к основному модулю. Его файловые
зависимости (`<имя модуля>.bc`) должны лежать рядом с ним. CLI связывает вызовы,
инициализирует каждую зависимость один раз в порядке импортов и затем запускает
основной модуль. `Std` предоставляет ВМ.

```sh
make run path/to/Main.lama
make run-bc path/to/Main.bc
```

`make run` сохраняет `.bc` рядом с исходником. Для компиляции модулей с импортами
в том же каталоге должны быть их интерфейсы `.i`.

## Флаги Make

| Флаг | По умолчанию | Действие |
| --- | --- | --- |
| `BUILD_DIR=out` | `build` | Выбрать другой каталог сборки |
| `PRESET=clang18-release` | `clang18` | Собрать в режиме Release |
| `LAMA_RUNTIME_ARCHIVE=/path/to/runtime.a` | Пусто | Использовать готовый архив с [ABI рантайма Lama](lama-virtual-machine/execution/src/runtime/runtime_abi.hpp) |
| `LAMA_RUNTIME_SOURCE_DIR=/path/to/runtime` | `Lama/runtime` | Выбрать каталог исходников и заголовков рантайма |

Рантайм либо берётся из готового архива (`LAMA_RUNTIME_ARCHIVE`), либо собирается
из исходников (`LAMA_RUNTIME_SOURCE_DIR`). Заголовки в обоих случаях берутся из
`LAMA_RUNTIME_SOURCE_DIR`.
