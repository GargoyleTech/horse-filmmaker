%module misc
%{
#include "color.h"
%}
class Color {
public:
    Color();
    Color(int r,int g,int b);
    Color(int r,int g,int b,int a);
    void SetColor(int r,int g,int b,int a);
    int r() const;
    int g() const;
    int b() const;
    int a() const;
    int GetRawColor() const;
    void SetRawColor(int raw);
};
