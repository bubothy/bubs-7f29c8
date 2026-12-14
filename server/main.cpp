#include <iostream>
#include <string_view>
int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "--version") {
        std::cout << "RCCService 0.0.1-alpha\n";
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--self-test") {
        std::cout << "Bootstrap executable operational\n";
        return 0;
    }
    std::cerr << "Usage: rccservice --version | --self-test\n";
    return 2;
}
