#include "datamodel.h"
int main() {
    using D=rcc::DataModel;
    D world(4), other(0);
    auto root=world.get(world.root());
    if (!root || root->kind!=D::Kind::root || root->parent || root->name!="DataModel") return 1;
    if (world.create(D::Kind::root,"bad",1) || world.create(D::Kind::part,"",1) ||
        world.create(D::Kind::part,"bad",999) || world.create(D::Kind::part,std::string(129,'x'),1) ||
        world.create(D::Kind::part,std::string_view("x\0y",3),1)) return 2;
    auto folder=world.create(D::Kind::folder,"World",1);
    if (!folder) return 3;
    auto model=world.create(D::Kind::model,"Building",*folder);
    if (!model) return 4;
    auto part=world.create(D::Kind::part,"Wall",*model);
    if (!part || world.size()!=4 || world.create(D::Kind::part,"extra",1)) return 5;
    auto p=world.get(*part);
    if (!p || p->parent!=*model || p->name!="Wall" || p->kind!=D::Kind::part) return 6;
    if (other.size()!=1 || other.get(*part) || other.create(D::Kind::folder,"extra",1)) return 7;
    return 0;
    return 0;
}
