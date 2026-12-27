# Лабораторна робота №4

Вдосконалення структури коду графічного редактора (C++, Win32 API).

Номер у журналі Ж = 17 (непарний) -> глобальний статичний об'єкт класу `MyEditor`:

```cpp
static MyEditor editor;   // Lab4.cpp
```

Кольори і стилі фігур - як у Лаб3 (Ж = 18): прямокутник по двох кутах, чорний контур
без заповнення; еліпс від центру до кута, чорний контур і сіре заповнення.
"Гумовий" слід для всіх фігур - пунктирна лінія. Масив: `Shape** pcshape = new Shape*[118]`.

Нові фігури (множинне успадкування):

- `LineOOShape : LineShape, EllipseShape` - лінія з кружечками на кінцях;
- `CubeShape : LineShape, RectShape` - каркас куба (дві грані + чотири ребра).

`LineShape`, `RectShape`, `EllipseShape` і `PointShape` успадковують `Shape` віртуально
(`public virtual Shape`), тому в нових фігурах одна копія координат - проблема ромба знята.

Файли:

- `Shape.h`, `Shape.cpp` - ієрархія фігур, метод `Show(HDC, bool rubber)`;
- `MyEditor.h`, `MyEditor.cpp` - масив фігур, введення мишею, малювання;
- `Lab4.cpp` - головне вікно, меню, Toolbar на 6 кнопок з підказками.

## Діаграма класів

```mermaid
classDiagram
    class Shape {
        <<abstract>>
        #xs1, ys1, xs2, ys2
        +Set(x1, y1, x2, y2)
        +Show(dc, rubber)*
        +Clone()*
    }
    Shape <|-- PointShape : virtual
    Shape <|-- LineShape : virtual
    Shape <|-- RectShape : virtual
    Shape <|-- EllipseShape : virtual
    LineShape <|-- LineOOShape
    EllipseShape <|-- LineOOShape
    LineShape <|-- CubeShape
    RectShape <|-- CubeShape
    class MyEditor {
        -Shape** pcshape
        -Shape* current
        +Start(Shape*)
        +OnLBdown() OnMouseMove() OnLBup()
        +OnPaint()
    }
    MyEditor o-- Shape
    MainWindow ..> MyEditor
```

## Збірка

```powershell
C:\msys64\ucrt64\bin\g++.exe -std=c++17 -Wall -Wextra -municode -mwindows -static -static-libgcc -static-libstdc++ Lab4.cpp Shape.cpp MyEditor.cpp -lcomctl32 -o Lab4.exe
.\Lab4.exe
```
