# Lama Virtual Machine

ДЗ2 по курсу «Виртуальные машины». Разработка в VS Code Dev Container:
Linux x86_64, Clang 18, C++20, CMake 3.26+.

Откройте папку через `Dev Containers: Reopen in Container`.
При первом запуске автоматически собирается Lama и настраивается clangd.
В CMake Tools можно выбрать проект `bytecode-dumper` или `lama-virtual-machine`
и пресет `Lama Devcontainer Clang 18`.

Команды из корня проекта:

| Команда | Действие |
| --- | --- |
| `make lama` | Собрать и установить Lama |
| `make tooling` | Обновить `compile_commands.json` для Lama и обоих CMake-проектов |
| `make bytecode-dumper` | Собрать [дампер](bytecode-dumper/README.md) |
| `make lama-virtual-machine` | Собрать ВМ в `build/clang18/lama-virtual-machine/` |
| `make test` | Собрать ВМ и дампер, запустить тесты |
| `make update-goldens` | Принять изменения эталонов дампера из последнего прогона через `dune promote` |

Для другого каталога сборки используйте `make test BUILD_DIR=out`. Для Release
добавьте `PRESET=clang18-release`. `make tooling` обновляет базы clangd в
стандартном каталоге `build/`.

Запуск демонстрационной ВМ:

```sh
./build/clang18/lama-virtual-machine/lama-virtual-machine
```

## Рантайм Lama

По умолчанию CMake собирает `Lama/runtime/` с `LAMA_ENV=0` при сборке ВМ.
Архив лежит в `lama-runtime/runtime.a` внутри каталога сборки.

Готовый архив с [ABI рантайма Lama](lama-virtual-machine/execution/src/runtime/runtime_abi.hpp)
передаётся через `LAMA_RUNTIME_ARCHIVE`.

```sh
make lama-virtual-machine LAMA_RUNTIME_ARCHIVE=/path/to/runtime.a
```

При прямом запуске CMake задайте `-DLAMA_RUNTIME_ARCHIVE=/path/to/runtime.a`.
Для другого каталога исходников или заголовков используйте
`LAMA_RUNTIME_SOURCE_DIR`.
