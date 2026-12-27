#pragma once

#include <windows.h>

class Shape {
public:
    virtual ~Shape() = default;
    void Set(long x1, long y1, long x2, long y2);
    virtual void Show(HDC dc, bool rubber) = 0;
    virtual Shape* Clone() const = 0;

protected:
    long xs1{}, ys1{}, xs2{}, ys2{};
};

class PointShape : public virtual Shape {
public:
    void Show(HDC dc, bool rubber) override;
    Shape* Clone() const override { return new PointShape(*this); }
};

class LineShape : public virtual Shape {
public:
    void Show(HDC dc, bool rubber) override;
    Shape* Clone() const override { return new LineShape(*this); }
};

class RectShape : public virtual Shape {
public:
    void Show(HDC dc, bool rubber) override;
    Shape* Clone() const override { return new RectShape(*this); }
};

class EllipseShape : public virtual Shape {
public:
    void Show(HDC dc, bool rubber) override;
    Shape* Clone() const override { return new EllipseShape(*this); }
};

class LineOOShape : public LineShape, public EllipseShape {
public:
    void Show(HDC dc, bool rubber) override;
    Shape* Clone() const override { return new LineOOShape(*this); }
};

class CubeShape : public LineShape, public RectShape {
public:
    void Show(HDC dc, bool rubber) override;
    Shape* Clone() const override { return new CubeShape(*this); }
};
