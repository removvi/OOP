#include "Shape.h"
#include <algorithm>
#include <cstdlib>
#include <cstring>

namespace {
constexpr COLORREF Ink = RGB(0, 0, 0);
constexpr COLORREF EllipseFill = RGB(128, 128, 128);
constexpr long CircleRadius = 8;

class GdiScope {
public:
    GdiScope(HDC dc, bool rubber, bool hollow, COLORREF fill = Ink) : dc_(dc) {
        pen_ = rubber ? CreatePen(PS_DOT, 1, Ink) : CreatePen(PS_SOLID, 2, Ink);
        oldPen_ = SelectObject(dc_, pen_);
        SetBkMode(dc_, TRANSPARENT);
        if (rubber || hollow) {
            oldBrush_ = SelectObject(dc_, GetStockObject(HOLLOW_BRUSH));
        } else {
            brush_ = CreateSolidBrush(fill);
            oldBrush_ = SelectObject(dc_, brush_);
        }
    }
    ~GdiScope() {
        SelectObject(dc_, oldBrush_);
        SelectObject(dc_, oldPen_);
        DeleteObject(pen_);
        if (brush_) DeleteObject(brush_);
    }
    GdiScope(const GdiScope&) = delete;
    GdiScope& operator=(const GdiScope&) = delete;

private:
    HDC dc_;
    HPEN pen_{};
    HBRUSH brush_{};
    HGDIOBJ oldPen_{};
    HGDIOBJ oldBrush_{};
};

RECT Normalize(long x1, long y1, long x2, long y2) {
    return { (std::min)(x1, x2), (std::min)(y1, y2), (std::max)(x1, x2), (std::max)(y1, y2) };
}

long CubeOffset(long x1, long y1, long x2, long y2) {
    return (std::min)(std::labs(x2 - x1), std::labs(y2 - y1)) / 3;
}
}

void Shape::Set(long x1, long y1, long x2, long y2) {
    xs1 = x1; ys1 = y1; xs2 = x2; ys2 = y2;
}

void Shape::Get(long& x1, long& y1, long& x2, long& y2) const {
    x1 = xs1; y1 = ys1; x2 = xs2; y2 = ys2;
}

RECT Shape::Bounds() const {
    return Normalize(xs1, ys1, xs2, ys2);
}

void PointShape::Show(HDC dc, bool rubber) {
    GdiScope gdi(dc, rubber, false, Ink);
    Ellipse(dc, xs1 - 3, ys1 - 3, xs1 + 4, ys1 + 4);
}

RECT PointShape::Bounds() const {
    return { xs1 - 4, ys1 - 4, xs1 + 5, ys1 + 5 };
}

void LineShape::Show(HDC dc, bool rubber) {
    GdiScope gdi(dc, rubber, true);
    MoveToEx(dc, xs1, ys1, nullptr);
    LineTo(dc, xs2, ys2);
}

void RectShape::Show(HDC dc, bool rubber) {
    GdiScope gdi(dc, rubber, true);
    RECT r = Normalize(xs1, ys1, xs2, ys2);
    Rectangle(dc, r.left, r.top, r.right, r.bottom);
}

void EllipseShape::Show(HDC dc, bool rubber) {
    GdiScope gdi(dc, rubber, false, EllipseFill);
    RECT r = EllipseShape::Bounds();
    Ellipse(dc, r.left, r.top, r.right, r.bottom);
}

RECT EllipseShape::Bounds() const {
    long rx = std::labs(xs2 - xs1);
    long ry = std::labs(ys2 - ys1);
    return { xs1 - rx, ys1 - ry, xs1 + rx, ys1 + ry };
}

void LineOOShape::Show(HDC dc, bool rubber) {
    const long x1 = xs1, y1 = ys1, x2 = xs2, y2 = ys2;
    LineShape::Show(dc, rubber);
    Set(x1, y1, x1 + CircleRadius, y1 + CircleRadius);
    EllipseShape::Show(dc, rubber);
    Set(x2, y2, x2 + CircleRadius, y2 + CircleRadius);
    EllipseShape::Show(dc, rubber);
    Set(x1, y1, x2, y2);
}

RECT LineOOShape::Bounds() const {
    RECT r = Normalize(xs1, ys1, xs2, ys2);
    InflateRect(&r, CircleRadius, CircleRadius);
    return r;
}

void CubeShape::Show(HDC dc, bool rubber) {
    const long x1 = xs1, y1 = ys1, x2 = xs2, y2 = ys2;
    const long d = CubeOffset(x1, y1, x2, y2);
    const long dx = d, dy = -d;

    RectShape::Show(dc, rubber);
    Set(x1 + dx, y1 + dy, x2 + dx, y2 + dy);
    RectShape::Show(dc, rubber);

    const long xs[2] = { x1, x2 };
    const long ys[2] = { y1, y2 };
    for (long x : xs) {
        for (long y : ys) {
            Set(x, y, x + dx, y + dy);
            LineShape::Show(dc, rubber);
        }
    }
    Set(x1, y1, x2, y2);
}

RECT CubeShape::Bounds() const {
    RECT r = Normalize(xs1, ys1, xs2, ys2);
    long d = CubeOffset(xs1, ys1, xs2, ys2);
    r.right += d;
    r.top -= d;
    return r;
}

const std::vector<ShapeType>& ShapeTypes() {
    static const std::vector<ShapeType> types = {
        { L"Малювати крапку",             [] () -> Shape* { return new PointShape; },   { 12, 12, 12, 12 } },
        { L"Малювати лінію",              [] () -> Shape* { return new LineShape; },    { 4, 19, 20, 5 } },
        { L"Малювати прямокутник",        [] () -> Shape* { return new RectShape; },    { 4, 6, 20, 18 } },
        { L"Малювати еліпс",              [] () -> Shape* { return new EllipseShape; }, { 12, 12, 20, 18 } },
        { L"Малювати лінію з кружечками", [] () -> Shape* { return new LineOOShape; },  { 5, 18, 19, 6 } },
        { L"Малювати каркас куба",        [] () -> Shape* { return new CubeShape; },    { 3, 9, 16, 21 } },
    };
    return types;
}

Shape* CreateShapeByKey(const char* key) {
    for (const ShapeType& type : ShapeTypes()) {
        Shape* shape = type.create();
        if (std::strcmp(shape->Key(), key) == 0) return shape;
        delete shape;
    }
    return nullptr;
}
