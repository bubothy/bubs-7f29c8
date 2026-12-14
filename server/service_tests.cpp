#include "datamodel.h"
int main(){
    using D=rcc::DataModel;
    D w(8), other(8);
    auto ws=w.getService("Workspace");
    if(!ws || w.getService("Workspace")!=ws || w.size()!=2 || w.getService("Unknown")) return 1;
    auto p=w.create(D::Kind::part,"Part",*ws);
    auto fake=w.create(D::Kind::folder,"Players",1);
    auto players=w.getService("Players");
    if(!p||!fake||!players||players==fake||w.get(*players)->kind!=D::Kind::service) return 2;
    if(w.destroy(*ws)||w.setParent(*ws,*fake)||w.setProperty(*ws,"Name",std::string("X"))||w.create(D::Kind::service,"Fake",1)) return 3;
    if(!w.getService("Lighting")||!w.getService("ReplicatedStorage")||!w.getService("ServerStorage")||w.size()!=8) return 4;
    if(w.create(D::Kind::part,"Full",*ws)||w.getService("Workspace")!=ws||!w.destroy(*p)) return 5;
    if(!other.getService("Workspace")||other.size()!=2||!other.children(*other.getService("Workspace")).empty()) return 6;
    D tiny(1);
    if(tiny.getService("Workspace")||tiny.size()!=1) return 7;
    return 0;
    return 0;
}
