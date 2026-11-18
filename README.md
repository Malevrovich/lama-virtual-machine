# Lama Virtual Machine

ДЗ2 по курсу «Виртуальные машины». Разработка в VS Code Dev Container:
Linux x86_64, Clang 18, C++20.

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
| `make test-lama-virtual-machine` | Собрать ВМ и запустить её тесты |
| `make examples` | Скомпилировать примеры и сохранить `.bc` и `.dump.txt` рядом с `.lama` |
| `make clean-examples` | Удалить `.bc`, `.i` и `.dump.txt` из папок примеров |

Чтобы загрузить файл байткода и проверить его структуру:

```sh
./build/clang18/lama-virtual-machine/lama-virtual-machine path/to/program.bc
```
