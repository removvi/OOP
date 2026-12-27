#include "Shape.h"
#include <algorithm>
#include <cstdlib>

namespace {
constexpr COLORREF Ink = RGB(0, 0, 0);
constexpr COLORREF EllipseFill = RGB(128, 128, 128);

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
}

void Shape::Set(long x1, long y1, long x2, long y2) {
    xs1 = x1;
    ys1 = y1;
    xs2 = x2;
    ys2 = y2;
}

void PointShape::Show(HDC dc, bool rubber) {
    GdiScope gdi(dc, rubber, false, Ink);
    Ellipse(dc, xs1 - 3, ys1 - 3, xs1 + 4, ys1 + 4);
}

void LineShape::Show(HDC dc, bool rubber) {
    GdiScope gdi(dc, rubber, true);
    MoveToEx(dc, xs1, ys1, nullptr);
    LineTo(dc, xs2, ys2);
}

void RectShape::Show(HDC dc, bool rubber) {
    GdiScope gdi(dc, rubber, true);
    Rectangle(dc, (std::min)(xs1, xs2), (std::min)(ys1, ys2),
        (std::max)(xs1, xs2), (std::max)(ys1, ys2));
}

void EllipseShape::Show(HDC dc, bool rubber) {
    GdiScope gdi(dc, rubber, false, EllipseFill);
    long rx = std::labs(xs2 - xs1);
    long ry = std::labs(ys2 - ys1);
    Ellipse(dc, xs1 - rx, ys1 - ry, xs1 + rx, ys1 + ry);
}

void LineOOShape::Show(HDC dc, bool rubber) {
    const long x1 = xs1, y1 = ys1, x2 = xs2, y2 = ys2;
    constexpr long r = 8;

    LineShape::Show(dc, rubber);

    Set(x1, y1, x1 + r, y1 + r);
    EllipseShape::Show(dc, rubber);
    Set(x2, y2, x2 + r, y2 + r);
    EllipseShape::Show(dc, rubber);

    Set(x1, y1, x2, y2);
}

void CubeShape::Show(HDC dc, bool rubber) {
    const long x1 = xs1, y1 = ys1, x2 = xs2, y2 = ys2;
    const long d = (std::min)(std::labs(x2 - x1), std::labs(y2 - y1)) / 3;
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
