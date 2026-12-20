# Домашние работы по C++

- [№ 2. Билеты на поезд](hw02/) · [Код](hw02/src/solution.cpp) · [Разбор тестов](hw02/answer.md)
- [№ 3. Таблица соревнования после апелляций](hw03/) · [Код](hw03/src/solution.cpp) · [Разбор тестов](hw03/answer.md)
- [№ 4. Слияние редакторских правок](hw04/) · [Код](hw04/src/solution.cpp) · [Разбор тестов](hw04/answer.md)
- [№ 5. Архив с общими блоками](hw05/) · [Код](hw05/src/solution.cpp) · [Разбор тестов](hw05/answer.md)
- [№ 6. Планировщик инкрементальной сборки](hw06/) · [Код](hw06/src/solution.cpp) · [Разбор тестов](hw06/answer.md)

## Сборка и проверка

Требуются CMake 3.21 или новее и компилятор с поддержкой C++23.
Для примера приведены команды для работы № 2. Для другой работы замените `hw02` на имя её папки.

```sh
cd hw02
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
cmake --build build --config Debug --target check_mine
```
