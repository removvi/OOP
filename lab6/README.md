# Лабораторна робота №6

Система з трьох незалежних програм, керованих повідомленнями (C++, Win32 API).

Ж = 17 -> варіант 17 mod 4 = 1:

- `Lab6.exe` - менеджер: діалог з параметрами n, Min, Max, запуск і розташування інших програм;
- `Object2.exe` - створює матрицю n x n цілих чисел у діапазоні Min-Max, показує її і пише в Clipboard текстом;
- `Object3.exe` - читає матрицю з Clipboard, показує її і значення детермінанта.

Обмеження вводу: n від 1 до 10, Min <= Max, значення від -1000 до 1000.

Як це працює:

1. Користувач: "Робота -> Виконати...", вводить параметри, натискає "Виконати".
2. Lab6 шукає вікна Object2/Object3 через `FindWindow`. Якщо програми не запущені - запускає
   `CreateProcess` з тієї ж папки, де лежить Lab6.exe. Якщо вже запущені - використовує їх.
3. Lab6 розставляє три вікна поруч (`SetWindowPos`).
4. Lab6 -> Object2: `WM_COPYDATA` зі структурою `MatrixParams`.
5. Object2 генерує матрицю, пише її в Clipboard (`CF_UNICODETEXT`) і надсилає Lab6 `MsgDataReady`.
6. Lab6 -> Object3: `MsgReadClipboard`.
7. Object3 читає Clipboard, рахує детермінант методом Гауса і відповідає Lab6 через `WM_COPYDATA`.
8. При закритті Lab6 надсилає `WM_CLOSE` обом програмам.

`MsgDataReady` і `MsgReadClipboard` отримані через `RegisterWindowMessage`, тому мають
однаковий номер у всіх трьох процесах. Спільні імена класів вікон - у `Common.h`.

## Схема послідовності повідомлень

```mermaid
sequenceDiagram
    actor U as Користувач
    participant L as Lab6
    participant O2 as Object2
    participant C as Clipboard
    participant O3 as Object3
    U->>L: Виконати (n, Min, Max)
    L->>L: FindWindow / CreateProcess
    L->>O2: WM_COPYDATA (n, Min, Max)
    O2->>O2: генерація матриці
    O2->>C: SetClipboardData (текст)
    O2-->>L: MsgDataReady
    L->>O3: MsgReadClipboard
    O3->>C: GetClipboardData
    O3->>O3: детермінант
    O3-->>L: WM_COPYDATA ("det = ...")
    U->>L: закриття
    L->>O2: WM_CLOSE
    L->>O3: WM_CLOSE
```

## Збірка

Усі три exe мають лежати в одній папці.

```powershell
$gpp = "C:\msys64\ucrt64\bin\g++.exe"
$flags = "-std=c++17", "-Wall", "-Wextra", "-municode", "-mwindows", "-static", "-static-libgcc", "-static-libstdc++"
& $gpp @flags Lab6.cpp -o Lab6.exe
& $gpp @flags Object2.cpp -o Object2.exe
& $gpp @flags Object3.cpp -o Object3.exe
.\Lab6.exe
```
