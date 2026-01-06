#include "MessageHandler.h"
#include <sstream>
#include <algorithm>
#include <iostream>

MessageHandler::MessageHandler() {
    // Đăng ký các lệnh
    commandHandlers["/name"] = [this](Client* client, const std::string& args) {
        return handleName(client, args);
    };
    
    commandHandlers["/list"] = [this](Client* client, const std::string& args) {
        return handleList(client, args);
    };
    
    commandHandlers["/whis"] = [this](Client* client, const std::string& args) {
        return handleWhisper(client, args);
    };
    
    commandHandlers["/help"] = [this](Client* client, const std::string& args) {
        return handleHelp(client, args);
    };
}

void MessageHandler::addClient(Client* client) {
    clients.push_back(client);
}

void MessageHandler::removeClient(Client* client) {
    clients.erase(
        std::remove_if(clients.begin(), clients.end(),
            [client](Client* c) { return c == client; }),
        clients.end()
    );
}

std::string MessageHandler::processMessage(Client* sender, const std::string& message) {
    std::string trimmedMsg = message;
    trimmedMsg.erase(trimmedMsg.find_last_not_of(" \n\r\t") + 1);
    
    // Kiểm tra nếu là lệnh
    if (!trimmedMsg.empty() && trimmedMsg[0] == '/') {
        std::istringstream iss(trimmedMsg.substr(1));
        std::string command;
        std::string args;
        
        iss >> command;
        std::getline(iss, args);
        
        // Xóa khoảng trắng đầu dòng của args
        if (!args.empty() && args[0] == ' ') {
            args.erase(0, 1);
        }
        
        auto it = commandHandlers.find(command);
        if (it != commandHandlers.end()) {
            return it->second(sender, args);
        } else {
            return "[SERVER] Lenh khong hop le. Su dung /help de xem cac lenh.\n";
        }
    }
    
    // Nếu là tin nhắn thông thường
    std::string formattedMsg = "[" + sender->getUsername() + "]: " + trimmedMsg + "\n";
    broadcastMessage(formattedMsg, sender);
    return ""; // Không cần trả về gì cho sender
}

std::string MessageHandler::handleName(Client* client, const std::string& args) {
    if (args.empty()) {
        return "[SERVER] Vui long nhap ten: /name <ten_moi>\n";
    }
    
    std::string newName = args;
    newName.erase(newName.find_last_not_of(" \n\r\t") + 1);
    
    if (newName.empty()) {
        return "[SERVER] Ten khong hop le!\n";
    }
    
    std::string oldName = client->getUsername();
    client->setUsername(newName);
    
    std::string broadcastMsg = "[SERVER] " + oldName + " da doi ten thanh " + newName + "\n";
    broadcastMessage(broadcastMsg, client);
    
    return "[SERVER] Ban da doi ten thanh " + newName + "\n";
}

std::string MessageHandler::handleList(Client* client, const std::string& args) {
    std::string result = "[SERVER] Nguoi dang online (" + std::to_string(clients.size()) + "):\n";
    
    for (const auto& c : clients) {
        if (c->getIsConnected()) {
            result += "  [" + std::to_string(c->getId()) + "] " + c->getUsername() + "\n";
        }
    }
    
    return result;
}

std::string MessageHandler::handleWhisper(Client* client, const std::string& args) {
    std::istringstream iss(args);
    std::string targetIdStr;
    std::string message;
    
    iss >> targetIdStr;
    std::getline(iss, message);
    
    if (targetIdStr.empty() || message.empty()) {
        return "[SERVER] Cu phap: /whis <id> <tin nhan>\n";
    }
    
    try {
        int targetId = std::stoi(targetIdStr);
        Client* target = findClientById(targetId);
        
        if (!target || !target->getIsConnected()) {
            return "[SERVER] Khong tim thay nguoi dung voi ID: " + targetIdStr + "\n";
        }
        
        if (target == client) {
            return "[SERVER] Ban khong the gui tin nhan cho chinh minh!\n";
        }
        
        // Xóa khoảng trắng đầu dòng
        message.erase(0, message.find_first_not_of(" \t"));
        
        std::string privateMsg = "[PRIVATE from " + client->getUsername() + "]: " + message + "\n";
        target->sendMessage(privateMsg);
        
        return "[PRIVATE to " + target->getUsername() + "]: " + message + "\n";
    }
    catch (...) {
        return "[SERVER] ID khong hop le!\n";
    }
}

std::string MessageHandler::handleHelp(Client* client, const std::string& args) {
    std::string help = "[SERVER] CAC LENH HO TRO:\n";
    help += "  /name <ten>        - Doi ten hien thi\n";
    help += "  /list              - Hien thi nguoi dang online\n";
    help += "  /whis <id> <msg>   - Gui tin nhan rieng\n";
    help += "  /help              - Hien thi tro giup\n";
    help += "  /quit              - Thoat phong chat\n";
    return help;
}

void MessageHandler::broadcastMessage(const std::string& message, Client* exclude) {
    for (auto& client : clients) {
        if (client->getIsConnected() && client != exclude) {
            client->sendMessage(message);
        }
    }
}

bool MessageHandler::sendToClient(int clientId, const std::string& message) {
    Client* client = findClientById(clientId);
    if (client && client->getIsConnected()) {
        return client->sendMessage(message);
    }
    return false;
}

bool MessageHandler::sendToClient(Client* client, const std::string& message) {
    if (client && client->getIsConnected()) {
        return client->sendMessage(message);
    }
    return false;
}

std::vector<Client*> MessageHandler::getClients() const {
    return clients;
}

std::vector<std::string> MessageHandler::getClientList() const {
    std::vector<std::string> list;
    for (const auto& client : clients) {
        if (client->getIsConnected()) {
            list.push_back("[" + std::to_string(client->getId()) + "] " + client->getUsername());
        }
    }
    return list;
}

Client* MessageHandler::findClientById(int id) {
    for (auto& client : clients) {
        if (client->getId() == id) {
            return client;
        }
    }
    return nullptr;
}

Client* MessageHandler::findClientBySocket(SOCKET socket) {
    for (auto& client : clients) {
        if (client->getSocket() == socket) {
            return client;
        }
    }
    return nullptr;
}