# Проверки общего байтового слоя

Из корня проекта в devcontainer:

```sh
make lama-virtual-machine
ctest --test-dir build/clang18/lama-virtual-machine -L binary-io --output-on-failure --no-tests=error
```

Общий `make test` тоже включает эти проверки. Чтение и запись сверяются с
независимыми байтовыми образцами: signed/unsigned значения, границы i32/u32,
невыровненные адреса, запись одного младшего байта и сохранность соседних байтов.
Native-чтение и запись проверяются также на структуре без конструктора по
умолчанию, enum, int64, double, bool и std::array. Короткий span и избыточная
ширина записи отклоняются до чтения или изменения буфера.
