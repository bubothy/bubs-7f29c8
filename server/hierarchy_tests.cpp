#include "datamodel.h"
int main() {
    using D=rcc::DataModel;
    D w(8);
    auto a=w.create(D::Kind::folder,"A",1), b=w.create(D::Kind::folder,"B",1);
    if (!a || !b) return 1;
    auto c=w.create(D::Kind::model,"C",*a);
    if (!c) return 2;
    auto d=w.create(D::Kind::part,"D",*c), e=w.create(D::Kind::part,"D",*c);
    if (!d || !e) return 3;
    if (w.children(1)!=std::vector<D::Id>{*a,*b} ||
        w.descendants(*a)!=std::vector<D::Id>{*c,*d,*e} ||
        w.findFirstChild(*c,"D")!=d || w.findFirstChild(*a,"D")) return 4;
    if (!w.isDescendantOf(*d,*a) || w.isDescendantOf(*a,*a) ||
        w.setParent(*a,*d) || w.setParent(*c,*c) || w.setParent(1,*b) ||
        w.setParent(*c,999) || w.setParent(999,1)) return 5;
    if (!w.setParent(*c,*b) || !w.children(*a).empty() ||
        w.descendants(*b)!=std::vector<D::Id>{*c,*d,*e} ||
        w.isDescendantOf(*d,*a) || !w.isDescendantOf(*d,*b)) return 6;
    if (!w.setParent(*c,*b) || !w.children(999).empty() || !w.descendants(999).empty()) return 7;
    return 0;
    return 0;
}
