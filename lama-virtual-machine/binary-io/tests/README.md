# Проверки общего байтового слоя

Из корня проекта в devcontainer:

```sh
make lama-virtual-machine
ctest --test-dir build/clang18/lama-virtual-machine -L binary-io --output-on-failure --no-tests=error
```

Общий `make test` тоже включает эти проверки.
