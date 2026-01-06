#ifndef SERVER_H
#define SERVER_H

#include <winsock2.h>
#include <ws2tcpip.h>
#include <string>
#include <memory>
#include "Client.h"
#include "MessageHandler.h"
#include "ThreadPool.h"

class Server {
private:
    // Socket và kết nối
    SOCKET listenSocket;
    std::string ipAddress;
    std::string port;
    
    // Quản lý client và thread
    std::vector<std::unique_ptr<Client>> clients;
    std::unique_ptr<ThreadPool> threadPool;
    std::unique_ptr<MessageHandler> messageHandler;
    
    // Trạng thái server
    std::atomic<bool> isRunning;
    std::atomic<int> nextClientId;
    std::mutex clientsMutex;
    
    // Winsock
    WSADATA wsaData;
    
    // Phương thức khởi tạo
    bool initializeWinsock();
    bool createSocket();
    bool bindSocket();
    bool startListening();
    
    // Xử lý client
    void handleNewConnection(SOCKET clientSocket);
    void handleClientCommunication(Client* client);
    
    // Dọn dẹp
    void cleanup();
    
public:
    Server(const std::string& ip = "127.0.0.1", const std::string& port = "60000");
    ~Server();
    
    // Khởi động và dừng server
    bool start();
    void stop();
    
    // Getter
    bool getIsRunning() const;
    std::string getIpAddress() const;
    std::string getPort() const;
    int getClientCount() const;
    
    // Thống kê
    void printServerStats() const;
    
    // Lệnh từ console server
    void processServerCommand(const std::string& command);
};

#endif // SERVER_H