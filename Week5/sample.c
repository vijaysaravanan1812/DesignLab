#include <iostream>
#include <arpa/inet.h>

int main() {
    struct in_addr addr;
    inet_pton(AF_INET, "192.168.1.1", &addr);  // Convert IP string to binary
    std::cout << "Binary IP: " << addr.s_addr << std::endl;
    return 0;
}
