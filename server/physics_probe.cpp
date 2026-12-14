#include <Jolt/Jolt.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/RegisterTypes.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <cmath>
int main() {
    JPH::RegisterDefaultAllocator();
    JPH::Factory::sInstance = new JPH::Factory();
    JPH::RegisterTypes();
    int result=0;
    {
        JPH::BoxShapeSettings settings(JPH::Vec3(2,1,3));
        auto shape=settings.Create();
        if(shape.HasError()) result=1;
        else if(std::abs(shape.Get()->GetVolume()-48.0f)>0.001f) result=2;
    }
    JPH::UnregisterTypes();
    delete JPH::Factory::sInstance;
    JPH::Factory::sInstance=nullptr;
    return result;
}
