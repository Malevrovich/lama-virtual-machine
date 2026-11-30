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
| `make lama-virtual-machine` | Собрать каркас интерпретатора в `build/clang18/lama-virtual-machine/` |
| `make test` | Собрать ВМ и дампер, прогнать корпус, проверить roundtrip, формат дампа и границы переходов |
| `make update-goldens` | Принять изменения эталонов дампера из последнего прогона через `dune promote` |

Для другого каталога сборки используйте `make test BUILD_DIR=out`. Для Release
добавьте `PRESET=clang18-release`. `make tooling` обновляет базы clangd в
стандартном каталоге `build/`.

Чтобы загрузить секции файла байткода:

```sh
./build/clang18/lama-virtual-machine/lama-virtual-machine path/to/program.bc
```

Загрузчик проверяет заголовок, границы секций, таблицу строк и метаданные,
сохраняет код как массив байтов.
Семантические проверки индексированной последовательности сейчас выполняет
дампер. Каркас ВМ пока только загружает модуль; полный контроль входного
байткода перед исполнением будет добавлен на следующих этапах.
