# PV

Библиотека C++20 для дисконтирования денежных потоков. Сервис Cashflow связывает её с исполняемым файлом `cashflow-v2` и передаёт данные через Arrow в том же процессе. Самостоятельная очередь PV и запуск второго контейнера исключены из маршрута.

## Структура

Заголовки находятся в `include/pv/`, реализации в `src/`. Каждый слой собирается отдельной целью CMake.

| Цель | Назначение |
|---|---|
| [pv_domain](include/pv/domain) | Срок от даты оценки, подготовленная кривая, интерполяция и правила округления. |
| [pv_application](include/pv/application) | Сборка сценариев из точек, выбор scalar или AVX2, выдача порций результата через функцию-приёмник. |
| [pv_arrow](include/pv/adapters/arrow_adapter.hpp) | Проверка схемы, чтение колонок и построение RecordBatch. Включается через `PV_BUILD_ARROW`. |

Для нового источника данных используйте `CurveBuilder` и `PriceScenario`. Новый способ вычисления подключается через `AmountKernel`. Приёмник возвращает false, чтобы прекратить выдачу. Ссылки на порцию действуют только до возврата из функции.

## Контракт Arrow

`pv::LoadCurves` принимает таблицу с полями `bucket_id` (int32), `tenor_years` (float32), `scenario_code` (utf8) и `df` (float64 в процентах). `pv::Discount` принимает денежные потоки, подготовленные кривые, отчётную дату в днях Unix и режим вычисления. Срок равен разности дат платежа и оценки, делённой на 365. Результат сохраняет поля потока и добавляет `scenario_code` и `pv_amount`. Строки сгруппированы по сценарию и сохраняют порядок входных потоков внутри группы.

## Сборка и тестирование

CMake от 3.18, компилятор C++20 и GoogleTest. Для базовой сборки без Arrow опустите оба параметра `-DPV_*` и команду получения пути к PyArrow.

```bash
arrow=$(python -c 'from pathlib import Path; import pyarrow; print(Path(pyarrow.__file__).parent)')
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DPV_BUILD_ARROW=ON -DPV_ARROW_ROOT="$arrow"
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure --no-tests=error
cmake --install build --prefix "$PWD/out"
```

Пример подключения в CMake при установленном Arrow с конфигурацией CMake или заданном `PV_ARROW_ROOT` для PyArrow.

```cmake
set(PV_BUILD_TESTS OFF)
set(PV_BUILD_ARROW ON)
add_subdirectory("../tzummes_team_pv_worker" pv)
target_link_libraries(my_service PRIVATE pv_arrow)
```

## Выпуск

[CI](.github/workflows/workflow.yml) проверяет структуру, зависимости слоёв, clang-format 18.1.8, ASan/UBSan и Release с Arrow. Пакет `pv-linux-x86_64-arrow26.tar.gz` содержит заголовки и статические библиотеки. Потребитель предоставляет совместимую библиотеку Arrow 26. Аннотированный тег вида `v1.2.3` с сообщением и файлом `docs/release/v1.2.3.md` публикует пакет в GitHub Release.
