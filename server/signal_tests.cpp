#include "signal.h"
#include <stdexcept>
int main(){
    rcc::Signal s(2);
    int count=0;
    std::optional<rcc::Signal::Id> second, third;
    bool nestedRejected=false;
    auto first=s.connect([&](double n){
        count+=static_cast<int>(n);
        if(second) s.disconnect(*second);
        if(!third) third=s.connect([&](double){count+=100;});
        nestedRejected=!s.emit(1);
    });
    second=s.connect([&](double){count+=1000;});
    if(!first||!second||s.connect([](double){})||!s.emit(2)||count!=2||!nestedRejected||!third) return 1;
    if(!s.emit(3)||count!=105||s.connected(*second)||!s.disconnect(*first)) return 2;
    s.close();
    if(s.size()||s.emit(1)||s.connect([](double){})) return 3;
    rcc::Signal errors;
    auto bad=errors.connect([](double){throw std::runtime_error("test");});
    try{errors.emit(1);return 4;}catch(const std::runtime_error&){}
    if(!bad||!errors.disconnect(*bad)||!errors.emit(1)) return 5;
    return 0;
    return 0;
}
