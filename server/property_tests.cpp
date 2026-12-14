#include "datamodel.h"
int main(){
    using D=rcc::DataModel;
    D w(4);
    auto a=w.create(D::Kind::part,"A",1), b=w.create(D::Kind::folder,"B",1);
    if(!a||!b) return 1;
    if(w.getProperty(*a,"Size")!=D::Property{D::Vector3{4,1,2}} || w.getProperty(*a,"Anchored")!=D::Property{false}) return 2;
    if(!w.setProperty(*a,"Position",D::Vector3{1,2,3})||!w.setProperty(*a,"Color",D::Color3{1,0,0})||!w.setProperty(*a,"Anchored",true)||!w.setProperty(*a,"Transparency",0.5)) return 3;
    if(w.getProperty(*a,"Position")!=D::Property{D::Vector3{1,2,3}}||w.getProperty(*a,"Color")!=D::Property{D::Color3{1,0,0}}||w.getProperty(*a,"Anchored")!=D::Property{true}||w.getProperty(*a,"Transparency")!=D::Property{0.5}) return 4;
    if(w.setProperty(*a,"Size",D::Vector3{0,1,1})||w.setProperty(*a,"Transparency",2.0)||w.setProperty(*a,"Transparency",true)||w.setProperty(*a,"Position",D::Vector3{NAN,0,0})||w.setProperty(*a,"Color",D::Color3{0,0,INFINITY})||w.setProperty(*b,"Anchored",true)||w.getProperty(*b,"Size")||w.setProperty(1,"Name",std::string("X"))) return 5;
    if(w.getProperty(*a,"Transparency")!=D::Property{0.5}||!w.setProperty(*a,"Name",std::string("Renamed"))||w.findFirstChild(1,"Renamed")!=a||w.findFirstChild(1,"A")) return 6;
    if(!w.destroy(*a)||w.getProperty(*a,"Name")||w.setProperty(*a,"Anchored",false)) return 7;
    return 0;
    return 0;
}
