%module appframework
%{
#include "appframework/IAppSystem.h"
%}
// IFM owns all app systems. No Python construction or destruction.
%nodefaultctor IAppSystem;
%nodefaultdtor IAppSystem;
class IAppSystem {
public:
    int GetTier();
};
