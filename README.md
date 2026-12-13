# minimal-interpolation-pieces

Минимальные самостоятельные C-фрагменты для анализа кода GCC/Clang на RISC-V. Каждый scalar-файл в `src/pieces/` определяет одну функцию; каждый RVV-файл в `src/pieces/rvv/` — отдельную RVV-версию.

## Состав scalar-ядер

| Исходный файл | Функция | Запуск в `bench.c` |
|---|---|---|
| `lagrange.c` | `piece_lagrange` | `lagrange` |
| `barycentric_general.c` | `piece_barycentric_general` | `barycentric_general` |
| `barycentric_chebyshev_1.c` | `piece_barycentric_chebyshev_1` | `barycentric_chebyshev_1` |
| `barycentric_chebyshev_2.c` | `piece_barycentric_chebyshev_2` | `barycentric_chebyshev_2` |
| `newton_differences.c` | `piece_newton_differences` | `newton_differences` |
| `newton_coefficients.c` | `piece_newton_coefficients` | `newton_coefficients` |
| `ma.c` | `piece_ma` | `moving_average` |
| `ema.c` | `piece_ema` | `exponential_moving_average` |
| `quadratic_spline_coefficients.c` | `piece_quadratic_spline_coefficients` | `quadratic_spline_coefficients` |
| `natural_cubic_spline_coefficients.c` | `piece_natural_cubic_spline_coefficients` | `natural_cubic_spline_coefficients` |
| `natural_cubic_spline.c` | `piece_natural_cubic_spline` | `natural_cubic_spline_evaluation` |

Удалены устаревшие `barycentric.c` и отдельные генераторы Chebyshev-весов: они дублировали прежний интерфейс и не соответствовали трём самостоятельным барицентрическим реализациям.

## RVV

RVV-версии находятся отдельно и не входят в scalar-заголовок при обычной сборке:

- `ma_rvv.c` — `piece_ma_rvv`;
- `barycentric_rvv.c` — `piece_barycentric_rvv` (веса передаются готовым массивом);
- `barycentric_cheb2_rvv.c` — `piece_barycentric_cheb2_rvv`;
- `newton_differences_rvv.c` — `piece_newton_differences_rvv`;
- `newton_coefficients_rvv.c` — `piece_newton_coefficients_rvv`.

При сборке с `--march=rv64gcv` скрипт `run_qemu.py` автоматически добавляет все RVV-файлы к scalar-файлам. В `bench.c` RVV-вызовы включаются только при `__riscv_vector`. Для scalar-конфигураций RVV-исходники не компилируются.

## Сборка и измерение в QEMU

```sh
python3 scripts/run_qemu.py --compilers gcc clang --opt O2 O3 --march rv64gc
```

Чтобы включить RVV:

```sh
python3 scripts/run_qemu.py --compilers gcc clang --opt O2 O3 --march rv64gcv
```

Скрипт компилирует каждый исходный файл отдельно, линкует объектные файлы с `bench.c`, запускает программу через `qemu-riscv64` и сохраняет текстовые результаты в `results-qemu/`, включая сводный `all-results.txt`.

## Ассемблер

```sh
python3 scripts/build_analyze.py --compilers gcc clang --opt O0 O2 O3 --gcc-flags "-march=rv64gc -mabi=lp64d" --clang-flags "--target=riscv64-linux-gnu -march=rv64gc -mabi=lp64d" --no-bench
```

`build_analyze.py` анализирует scalar-файлы. RVV-исходники можно открыть отдельно в Compiler Explorer через `scripts/godbolt.py`, например:

```sh
python3 scripts/godbolt.py src/pieces/rvv/ma_rvv.c --compiler <compiler-id> --optimization=-O2 --flags="-march=rv64gcv -mabi=lp64d"
```

Бенчмарк содержит два разогревочных и семь измеряемых проходов. Результаты QEMU характеризуют выполнение в эмуляторе и не заменяют измерения на физическом RISC-V-процессоре.