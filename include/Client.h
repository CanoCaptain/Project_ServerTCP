#ifndef CLIENT_H
#define CLIENT_H

#include <winsock2.h>
#include <string>
#include <atomic>

class Client {
private:
    SOCKET socket;
    int id;
    std::string username;
    std::atomic<bool> isConnected;
    
public:
    Client(SOCKET clientSocket, int clientId);
    ~Client();
    
    // Getter/Setter
    SOCKET getSocket() const;
    int getId() const;
    std::string getUsername() const;
    void setUsername(const std::string& name);
    bool getIsConnected() const;
    void setIsConnected(bool status);
    
    // Phương thức giao tiếp
    bool sendMessage(const std::string& message);
    std::string receiveMessage();
    
    // Kiểm tra kết nối
    bool ping();
    
    // Đóng kết nối
    void disconnect();
};

#endif // CLIENT_H