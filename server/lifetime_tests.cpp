#include "datamodel.h"
int main() {
    using D=rcc::DataModel;
    D w(6);
    auto a=w.create(D::Kind::folder,"A",1), b=w.create(D::Kind::folder,"B",1);
    if (!a || !b) return 1;
    auto c=w.create(D::Kind::model,"C",*a);
    if (!c) return 2;
    auto d=w.create(D::Kind::part,"D",*c), e=w.create(D::Kind::part,"E",*b);
    if (!d || !e || w.size()!=6) return 3;
    if (w.destroy(1) || w.destroy(999) || !w.setParent(*e,*c)) return 4;
    if (!w.destroy(*a) || w.size()!=2 || w.get(*a) || w.get(*c) || w.get(*d) || w.get(*e)) return 5;
    if (!w.get(*b) || !w.children(*b).empty() || w.destroy(*a) || w.setParent(*b,*c)) return 6;
    auto f=w.create(D::Kind::part,"F",*b);
    if (!f || *f<=*e || w.create(D::Kind::part,"bad",*d)) return 7;
    if (!w.destroy(*f) || !w.destroy(*b) || w.size()!=1 || !w.get(1)) return 8;
    return 0;
    return 0;
}
