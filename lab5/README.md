# Лабораторна робота №5

Багатовіконний графічний редактор (C++, Win32 API).

Ж = 17 (непарний) -> `MyEditor` як Singleton Меєрса:

```cpp
MyEditor& MyEditor::Instance() {
    static MyEditor instance;
    return instance;
}
```

Кольори і стилі - як у Лаб4. Шість типів фігур, Toolbar з підказками.

Що зроблено:

- вікно таблиці - немодальний діалог, клас `MyTable` в окремому модулі `my_table.h/.cpp`;
  відкривається і закривається пунктом "Файл -> Таблиця об'єктів", закривається разом з програмою;
- "Файл -> Зберегти як..." - запис множини об'єктів у текстовий файл (приклад: `shapes_example.txt`);
- бонус 1: вибір рядка таблиці підсвічує об'єкт червоною пунктирною рамкою;
- бонус 2: кнопка "Видалити вибраний" (або Delete) вилучає об'єкт з масиву;
- бонус 3: "Файл -> Відкрити..." завантажує файл і показує об'єкти у вікні та таблиці.

`my_table` не підключає жодного файлу проєкту. Про вибір і видалення рядка він повідомляє
клієнта через callback-функції (`OnSelect`, `OnDelete`, `OnClosed`), а редактор повідомляє
про зміни через `SetOnChanged` - це патерн Observer.

Новий тип фігури додається без зміни існуючих модулів: новий клас + один рядок у `ShapeTypes()`
(меню, кнопка Toolbar, значок, підказка, запис і читання файлу беруться звідти автоматично).

Формат файлу:

```
# Lab5: type x1 y1 x2 y2
Rect 60 80 260 220
Ellipse 420 170 520 230
Cube 650 200 800 340
```

## Діаграма класів

```mermaid
classDiagram
    class Shape {
        <<abstract>>
        +Set() Get()
        +Show(dc, rubber)*
        +Clone()* Key()* Name()*
        +Bounds()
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
        <<singleton>>
        +Instance()$ MyEditor&
        +Start() Select() Remove()
        +Save() Load()
        +SetOnChanged(callback)
    }
    class MyTable {
        +Open() Close() SetRows()
        +OnSelect() OnDelete() OnClosed()
    }
    MyEditor o-- Shape
    MainWindow *-- MyTable
    MainWindow ..> MyEditor
```

## Збірка

```powershell
C:\msys64\ucrt64\bin\g++.exe -std=c++17 -Wall -Wextra -municode -mwindows -static -static-libgcc -static-libstdc++ Lab5.cpp Shape.cpp MyEditor.cpp my_table.cpp -lcomctl32 -lcomdlg32 -o Lab5.exe
.\Lab5.exe
```
