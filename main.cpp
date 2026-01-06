#include "Server.h"
#include <iostream>
#include <string>

int main() {
    std::cout << "========================================" << std::endl;
    std::cout << "   CHAT SERVER - MULTI CLIENT" << std::endl;
    std::cout << "========================================" << std::endl;
    
    std::string ip, port;
    std::cout << "Nhap dia chi IP (mac dinh: 127.0.0.1): ";
    std::getline(std::cin, ip);
    if (ip.empty()) ip = "127.0.0.1";
    
    std::cout << "Nhap port (mac dinh: 60000): ";
    std::getline(std::cin, port);
    if (port.empty()) port = "60000";
    
    // Tạo và khởi động server
    Server server(ip, port);
    
    if (!server.start()) {
        std::cerr << "[ERROR] Khong the khoi dong server!" << std::endl;
        return 1;
    }
    
    // Vòng lặp xử lý lệnh từ console server
    std::string command;
    while (server.getIsRunning()) {
        std::cout << "\nserver> ";
        std::getline(std::cin, command);
        
        if (command == "exit") {
            server.stop();
            break;
        }
        
        server.processServerCommand(command);
    }
    
    std::cout << "Chuong trinh da ket thuc." << std::endl;
    return 0;
}