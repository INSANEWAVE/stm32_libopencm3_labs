# STM32F407VET6 — сборка и прошивка через USB DFU

Памятка для проекта `stm32_libopencm3_labs` на Windows 10, PowerShell, CMake + Ninja, ARM GNU Toolchain и `dfu-util`.

> Основной сценарий: **собрать проект → преобразовать ELF в BIN → перевести плату в DFU → записать Flash → считать обратно и сравнить → вернуть плату в режим Flash**.

## 0. Исходные данные проекта

| Параметр | Значение |
|---|---|
| Плата | STM32-F4VE-V2.0 |
| Микроконтроллер | STM32F407VET6 |
| Объём Flash у STM32F407VE | 512 KiB |
| Язык проекта | C++17 (`src/main.cpp`) |
| Библиотека | libopencm3 |
| Каталог сборки | `build-ninja` |
| ELF после сборки | `build-ninja/src/mk_sw` |
| BIN для DFU | `build-ninja/firmware.bin` |
| Адрес начала внутренней Flash | `0x08000000` |
| DFU USB ID | `0483:df11` |

Команды ниже рассчитаны на запуск **из корня репозитория**:

```powershell
C:\Users\Insanewave\Documents\STM32_LABS\stm32_libopencm3_labs
```

Перейти в каталог проекта:

```powershell
cd C:\Users\Insanewave\Documents\STM32_LABS\stm32_libopencm3_labs
```

---

## 1. Подготовка PowerShell

Выполнять в каждом новом окне PowerShell, если пути к инструментам ещё не добавлены в `PATH`:

```powershell
$env:Path = "C:\Tools\bin;C:\msys64\usr\bin;C:\msys64\ucrt64\bin;$env:Path"
```

### Проверить, что инструменты доступны

```powershell
where.exe arm-none-eabi-g++
where.exe arm-none-eabi-objcopy
where.exe cmake
where.exe ninja
where.exe dfu-util
```

Проверить версии:

```powershell
arm-none-eabi-g++ --version
arm-none-eabi-objcopy --version
cmake --version
ninja --version
dfu-util --version
```

Ожидаемые основные инструменты в этой среде:

- ARM GNU Toolchain — `C:\Tools\bin`;
- CMake — 4.4.4;
- Ninja — 1.13.2;
- dfu-util — 0.11.

---

## 2. Конфигурация CMake

Обычная повторная сборка не требует повторной конфигурации. Конфигурировать каталог нужно при первом запуске, после изменения конфигурации CMake или при пересоздании каталога сборки.

```powershell
cmake -S . -B build-ninja -G Ninja -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
```

В корневом `CMakeLists.txt` уже задаётся toolchain-файл. Поэтому **не добавляй** к этой команде второй `-DCMAKE_TOOLCHAIN_FILE=...`.

Проверить доступные CMake presets:

```powershell
cmake --list-presets
```

Файл для IntelliSense после конфигурации:

```text
build-ninja/compile_commands.json
```

### Если каталог сборки оказался сконфигурирован другим генератором

Например, если CMake сообщает, что генератор отличается от ранее использованного, создай новый каталог сборки либо удали именно старый каталог сборки и сконфигурируй его заново.

**Осторожно: следующая команда удаляет каталог `build-ninja` целиком.** Использовать только если действительно нужно сбросить конфигурацию:

```powershell
Remove-Item -Recurse -Force .\build-ninja
```

Затем повторить конфигурацию:

```powershell
cmake -S . -B build-ninja -G Ninja -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
```

> Старый каталог `build` ранее был сконфигурирован генератором Visual Studio/MSVC. Для текущей работы используй `build-ninja` с Ninja.

---

## 3. Сборка прошивки

Основная команда сборки:

```powershell
cmake --build build-ninja --parallel 12
```

Если нужно выполнить чистую сборку без удаления конфигурации CMake:

```powershell
cmake --build build-ninja --target clean
cmake --build build-ninja --parallel 12
```

Проверить, что ELF-файл появился или обновился:

```powershell
Get-Item .\build-ninja\src\mk_sw | Select-Object Name, Length, LastWriteTime
```

Посмотреть размер секций ELF:

```powershell
arm-none-eabi-size .\build-ninja\src\mk_sw
```

Файл `mk_sw` без расширения — это нормально: это ELF-файл, а не готовый BIN.

---

## 4. Преобразование ELF в BIN

`dfu-util` в нашем сценарии записывает бинарный файл. После **каждой новой сборки** создавай BIN заново, чтобы случайно не прошить старую версию.

```powershell
arm-none-eabi-objcopy -O binary .\build-ninja\src\mk_sw .\build-ninja\firmware.bin
```

Проверить размер и дату BIN:

```powershell
Get-Item .\build-ninja\firmware.bin | Select-Object Name, Length, LastWriteTime
```

Посчитать SHA-256 (полезно для контроля файла):

```powershell
Get-FileHash .\build-ninja\firmware.bin -Algorithm SHA256
```

---

## 5. Перевод платы в USB DFU

Для входа в системный DFU bootloader на этой плате:

1. Отключить питание платы.
2. Установить переключатели загрузки в режим ISP: **B0 = 1, B1 = 0**.
3. Подключить USB.
4. При необходимости нажать RESET.

Проверить обнаружение DFU-устройства:

```powershell
dfu-util -l
```

Ожидаемый USB ID:

```text
0483:df11
```

Для внутренней Flash используем только интерфейс:

```text
alt=0  @Internal Flash /0x08000000/...
```

Остальные интерфейсы не трогать:

- `alt=1` — Option Bytes;
- `alt=2` — OTP Memory;
- `alt=3` — Device Feature.

### Если DFU-устройство не обнаружено

- Проверь положение B0/B1: для DFU нужен режим ISP (B0 = 1, B1 = 0).
- Проверь USB-кабель и подключение.
- В Windows для DFU-устройства должен быть установлен драйвер WinUSB. Ранее он был установлен через Zadig.

---

## 6. Запись прошивки во внутреннюю Flash

Перед записью убедись, что `firmware.bin` был создан после последней сборки.

```powershell
dfu-util -a 0 -s 0x08000000 -D .\build-ninja\firmware.bin -v
```

Успешное завершение выглядит так:

```text
File downloaded successfully
```

`dfu-util` сам стирает необходимые страницы Flash перед записью. Для обычной прошивки не нужно запускать отдельное стирание или mass erase.

### Предупреждения, которые уже встречались

- `Warning: Invalid DFU suffix signature` — BIN не содержит DFU suffix. В предыдущей успешной прошивке это предупреждение не помешало записи.
- `DFU state(10) = dfuERROR` в начале операции — в предыдущем успешном сеансе `dfu-util` очистил состояние (`Clearing status`), после чего устройство перешло в `dfuIDLE` и запись завершилась успешно.

Ориентируйся прежде всего на итог операции. Если ошибка не сбрасывается и вместо `File downloaded successfully` появляется сбой, не продолжай вслепую: переподключи плату в DFU и повторно проверь `dfu-util -l`.

---

## 7. Проверка записи: чтение Flash обратно

Сначала получить актуальный размер BIN в байтах:

```powershell
$size = (Get-Item .\build-ninja\firmware.bin).Length
```

Считать ровно столько же байт с адреса начала Flash:

```powershell
dfu-util -a 0 -s ("0x08000000:" + $size) -U .\build-ninja\readback.bin -v
```

Проверить размеры исходного и считанного файлов:

```powershell
Get-Item .\build-ninja\firmware.bin, .\build-ninja\readback.bin | Select-Object Name, Length
```

Сравнить файлы побайтно:

```powershell
fc.exe /b .\build-ninja\firmware.bin .\build-ninja\readback.bin
```

Успешный результат:

```text
FC: различия не найдены
```

Это подтверждает, что считанные байты совпадают с BIN-файлом.

При желании сравнить SHA-256:

```powershell
Get-FileHash .\build-ninja\firmware.bin, .\build-ninja\readback.bin -Algorithm SHA256
```

Хеши должны совпасть.

---

## 8. Запуск прошивки из внутренней Flash

После записи:

1. Отключить питание платы.
2. Перевести переключатели в режим Flash: **B0 = 0, B1 = 0**.
3. Подключить питание.
4. Нажать RESET.

Для STM32F407VE внутренняя Flash начинается с `0x08000000`.

---

## 9. Полный цикл прошивки — команды подряд

Этот блок — повседневная последовательность. Предполагается, что плата уже переведена в DFU (B0 = 1, B1 = 0).

```powershell
# 1. Пути к инструментам
$env:Path = "C:\Tools\bin;C:\msys64\usr\bin;C:\msys64\ucrt64\bin;$env:Path"

# 2. Сборка проекта
cmake --build build-ninja --parallel 12

# 3. Создание свежего BIN из ELF
arm-none-eabi-objcopy -O binary .\build-ninja\src\mk_sw .\build-ninja\firmware.bin

# 4. Проверка подключения DFU
dfu-util -l

# 5. Запись во внутреннюю Flash
dfu-util -a 0 -s 0x08000000 -D .\build-ninja\firmware.bin -v

# 6. Размер BIN в байтах
$size = (Get-Item .\build-ninja\firmware.bin).Length

# 7. Чтение записанного участка Flash обратно
dfu-util -a 0 -s ("0x08000000:" + $size) -U .\build-ninja\readback.bin -v

# 8. Побайтное сравнение
fc.exe /b .\build-ninja\firmware.bin .\build-ninja\readback.bin
```

После успешного сравнения выключи питание, установи B0 = 0 и B1 = 0, включи питание и нажми RESET.

---

## 10. Важные замечания и ограничения

1. **Всегда выполняй сборку и `objcopy` перед прошивкой.** Иначе можно случайно записать старый `firmware.bin`.
2. Адрес записи для нашего приложения: `0x08000000`.
3. Используй только `-a 0` — Internal Flash. Не записывай данные в Option Bytes, OTP или Device Feature.
4. STM32F407VET6 имеет 512 KiB Flash, диапазон адресов — `0x08000000`–`0x0807FFFF`.
5. В выводе DFU ранее отображалась карта памяти размером 1 MiB. Она не соответствует объёму Flash варианта STM32F407VE. Не делай вывод о реальном объёме памяти только по этому дескриптору и не пытайся записывать данные за пределы 512 KiB.
6. Не используй команды mass erase и не меняй Option Bytes для обычной прошивки.
7. Размер BIN меняется от сборки к сборке. Для чтения обратно используй `$size`, а не старое фиксированное число байт.
8. `openocd` для уже работающей схемы USB DFU не требуется.

---

## 11. Быстрая диагностика

### Проверить, где находятся исполняемые файлы

```powershell
where.exe arm-none-eabi-g++
where.exe cmake
where.exe ninja
where.exe dfu-util
```

### Проверить DFU

```powershell
dfu-util -l
```

### Проверить выходные файлы

```powershell
Get-Item .\build-ninja\src\mk_sw, .\build-ninja\firmware.bin | Select-Object Name, Length, LastWriteTime
```

### Проверить размер BIN

```powershell
(Get-Item .\build-ninja\firmware.bin).Length
```

### Посчитать хеш BIN

```powershell
Get-FileHash .\build-ninja\firmware.bin -Algorithm SHA256
```

### Проверить конфигурацию CMake

```powershell
cmake --list-presets
```

---

## 12. Краткая шпаргалка по режимам загрузки платы

По таблице режимов, приведённой для STM32-F4VE-V2.0:

| Режим | B0 | B1 |
|---|---:|---:|
| Flash | 0 | X |
| ISP / системный загрузчик | 1 | 0 |
| SRAM | 1 | 1 |

Для привычного запуска приложения из внутренней Flash устанавливай **B0 = 0**. Для USB DFU — **B0 = 1, B1 = 0**.
