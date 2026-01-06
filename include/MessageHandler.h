#ifndef MESSAGEHANDLER_H
#define MESSAGEHANDLER_H

#include <string>
#include <vector>
#include <functional>
#include <unordered_map>
#include "Client.h"

class MessageHandler {
public:
    using CommandHandler = std::function<std::string(Client*, const std::string&)>;
    
private:
    std::unordered_map<std::string, CommandHandler> commandHandlers;
    std::vector<Client*> clients;
    
    // Các hàm xử lý lệnh cụ thể
    std::string handleName(Client* client, const std::string& args);
    std::string handleList(Client* client, const std::string& args);
    std::string handleWhisper(Client* client, const std::string& args);
    std::string handleHelp(Client* client, const std::string& args);
    
public:
    MessageHandler();
    
    // Đăng ký client
    void addClient(Client* client);
    void removeClient(Client* client);
    
    // Xử lý tin nhắn
    std::string processMessage(Client* sender, const std::string& message);
    
    // Gửi tin nhắn
    void broadcastMessage(const std::string& message, Client* exclude = nullptr);
    bool sendToClient(int clientId, const std::string& message);
    bool sendToClient(Client* client, const std::string& message);
    
    // Lấy danh sách client
    std::vector<Client*> getClients() const;
    std::vector<std::string> getClientList() const;
    
    // Tìm client
    Client* findClientById(int id);
    Client* findClientBySocket(SOCKET socket);
};

#endif // MESSAGEHANDLER_H