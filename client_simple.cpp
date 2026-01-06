#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>
#include <thread>
#include <atomic>

#pragma comment(lib, "ws2_32.lib")

class ChatClient {
private:
    SOCKET socket;
    std::atomic<bool> isConnected;
    std::string serverIp;
    std::string serverPort;
    
    void receiveThread() {
        char buffer[1024];
        while (isConnected) {
            int bytesReceived = recv(socket, buffer, sizeof(buffer) - 1, 0);
            if (bytesReceived > 0) {
                buffer[bytesReceived] = '\0';
                std::cout << buffer;
            } else if (bytesReceived == 0) {
                std::cout << "\n[SERVER] Da ngat ket noi.\n";
                isConnected = false;
                break;
            } else {
                if (isConnected) {
                    std::cerr << "\n[ERROR] Ket noi bi loi.\n";
                }
                isConnected = false;
                break;
            }
        }
    }
    
public:
    ChatClient(const std::string& ip, const std::string& port) 
        : serverIp(ip), serverPort(port), socket(INVALID_SOCKET), isConnected(false) {}
    
    bool connectToServer() {
        WSADATA wsaData;
        if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
            std::cerr << "WSAStartup failed!" << std::endl;
            return false;
        }
        
        struct addrinfo *result = NULL, *ptr = NULL, hints;
        ZeroMemory(&hints, sizeof(hints));
        hints.ai_family = AF_UNSPEC;
        hints.ai_socktype = SOCK_STREAM;
        hints.ai_protocol = IPPROTO_TCP;
        
        int iResult = getaddrinfo(serverIp.c_str(), serverPort.c_str(), &hints, &result);
        if (iResult != 0) {
            std::cerr << "getaddrinfo failed: " << iResult << std::endl;
            WSACleanup();
            return false;
        }
        
        for (ptr = result; ptr != NULL; ptr = ptr->ai_next) {
            socket = socket(ptr->ai_family, ptr->ai_socktype, ptr->ai_protocol);
            if (socket == INVALID_SOCKET) {
                std::cerr << "socket failed: " << WSAGetLastError() << std::endl;
                WSACleanup();
                return false;
            }
            
            iResult = ::connect(socket, ptr->ai_addr, (int)ptr->ai_addrlen);
            if (iResult == SOCKET_ERROR) {
                closesocket(socket);
                socket = INVALID_SOCKET;
                continue;
            }
            break;
        }
        
        freeaddrinfo(result);
        
        if (socket == INVALID_SOCKET) {
            std::cerr << "Khong the ket noi den server!" << std::endl;
            WSACleanup();
            return false;
        }
        
        isConnected = true;
        return true;
    }
    
    void start() {
        std::thread receiver(&ChatClient::receiveThread, this);
        
        std::string message;
        while (isConnected) {
            std::getline(std::cin, message);
            
            if (!isConnected) break;
            
            if (message == "/quit") {
                isConnected = false;
                send(socket, message.c_str(), message.length(), 0);
                break;
            }
            
            if (!message.empty()) {
                send(socket, message.c_str(), message.length(), 0);
            }
        }
        
        if (receiver.joinable()) {
            receiver.join();
        }
        
        disconnect();
    }
    
    void disconnect() {
        if (socket != INVALID_SOCKET) {
            closesocket(socket);
            socket = INVALID_SOCKET;
        }
        WSACleanup();
    }
};

int main() {
    std::string ip, port;
    
    std::cout << "Nhap dia chi IP server (mac dinh: 127.0.0.1): ";
    std::getline(std::cin, ip);
    if (ip.empty()) ip = "127.0.0.1";
    
    std::cout << "Nhap port server (mac dinh: 8888): ";
    std::getline(std::cin, port);
    if (port.empty()) port = "8888";
    
    ChatClient client(ip, port);
    
    if (client.connectToServer()) {
        std::cout << "\nDa ket noi den server!" << std::endl;
        std::cout << "Su dung /help de xem cac lenh ho tro.\n" << std::endl;
        client.start();
    } else {
        std::cerr << "Khong the ket noi den server!" << std::endl;
        return 1;
    }
    
    return 0;
}