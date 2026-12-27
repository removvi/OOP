#pragma once

#include <windows.h>
#include <vector>

class Shape {
public:
    virtual ~Shape() = default;
    void Set(long x1, long y1, long x2, long y2);
    void Get(long& x1, long& y1, long& x2, long& y2) const;

    virtual void Show(HDC dc, bool rubber) = 0;
    virtual Shape* Clone() const = 0;
    virtual const char* Key() const = 0;
    virtual const wchar_t* Name() const = 0;
    virtual RECT Bounds() const;

protected:
    long xs1{}, ys1{}, xs2{}, ys2{};
};

class PointShape : public virtual Shape {
public:
    void Show(HDC dc, bool rubber) override;
    Shape* Clone() const override { return new PointShape(*this); }
    const char* Key() const override { return "Point"; }
    const wchar_t* Name() const override { return L"Крапка"; }
    RECT Bounds() const override;
};

class LineShape : public virtual Shape {
public:
    void Show(HDC dc, bool rubber) override;
    Shape* Clone() const override { return new LineShape(*this); }
    const char* Key() const override { return "Line"; }
    const wchar_t* Name() const override { return L"Лінія"; }
};

class RectShape : public virtual Shape {
public:
    void Show(HDC dc, bool rubber) override;
    Shape* Clone() const override { return new RectShape(*this); }
    const char* Key() const override { return "Rect"; }
    const wchar_t* Name() const override { return L"Прямокутник"; }
};

class EllipseShape : public virtual Shape {
public:
    void Show(HDC dc, bool rubber) override;
    Shape* Clone() const override { return new EllipseShape(*this); }
    const char* Key() const override { return "Ellipse"; }
    const wchar_t* Name() const override { return L"Еліпс"; }
    RECT Bounds() const override;
};

class LineOOShape : public LineShape, public EllipseShape {
public:
    void Show(HDC dc, bool rubber) override;
    Shape* Clone() const override { return new LineOOShape(*this); }
    const char* Key() const override { return "LineOO"; }
    const wchar_t* Name() const override { return L"Лінія з кружечками"; }
    RECT Bounds() const override;
};

class CubeShape : public LineShape, public RectShape {
public:
    void Show(HDC dc, bool rubber) override;
    Shape* Clone() const override { return new CubeShape(*this); }
    const char* Key() const override { return "Cube"; }
    const wchar_t* Name() const override { return L"Каркас куба"; }
    RECT Bounds() const override;
};

struct ShapeType {
    const wchar_t* tooltip;
    Shape* (*create)();
    RECT icon;
};

const std::vector<ShapeType>& ShapeTypes();
Shape* CreateShapeByKey(const char* key);
