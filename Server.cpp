#include "Server.h"
#include <iostream>
#include <sstream>
#include <algorithm>

Server::Server(const std::string& ip, const std::string& port)
    : ipAddress(ip), port(port), isRunning(false), nextClientId(1),
      listenSocket(INVALID_SOCKET) {
    
    threadPool = std::make_unique<ThreadPool>(4); // 4 worker threads
    messageHandler = std::make_unique<MessageHandler>();
}

Server::~Server() {
    stop();
}

bool Server::initializeWinsock() {
    int result = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (result != 0) {
        std::cerr << "[ERROR] WSAStartup failed: " << result << std::endl;
        return false;
    }
    return true;
}

bool Server::createSocket() {
    struct addrinfo *result = NULL;
    struct addrinfo hints;
    
    ZeroMemory(&hints, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;
    hints.ai_flags = AI_PASSIVE;
    
    // Resolve server address and port
    int iResult = getaddrinfo(ipAddress.c_str(), port.c_str(), &hints, &result);
    if (iResult != 0) {
        std::cerr << "[ERROR] getaddrinfo failed: " << iResult << std::endl;
        WSACleanup();
        return false;
    }
    
    // Create socket
    listenSocket = socket(result->ai_family, result->ai_socktype, result->ai_protocol);
    if (listenSocket == INVALID_SOCKET) {
        std::cerr << "[ERROR] socket failed: " << WSAGetLastError() << std::endl;
        freeaddrinfo(result);
        WSACleanup();
        return false;
    }
    
    // Bind socket
    iResult = bind(listenSocket, result->ai_addr, (int)result->ai_addrlen);
    if (iResult == SOCKET_ERROR) {
        std::cerr << "[ERROR] bind failed: " << WSAGetLastError() << std::endl;
        freeaddrinfo(result);
        closesocket(listenSocket);
        WSACleanup();
        return false;
    }
    
    freeaddrinfo(result);
    return true;
}

bool Server::startListening() {
    if (listen(listenSocket, SOMAXCONN) == SOCKET_ERROR) {
        std::cerr << "[ERROR] listen failed: " << WSAGetLastError() << std::endl;
        closesocket(listenSocket);
        WSACleanup();
        return false;
    }
    return true;
}

bool Server::start() {
    std::cout << "[SERVER] Dang khoi dong server..." << std::endl;
    
    if (!initializeWinsock()) return false;
    if (!createSocket()) return false;
    if (!startListening()) return false;
    
    isRunning = true;
    std::cout << "[SERVER] Server da khoi dong thanh cong!" << std::endl;
    std::cout << "[SERVER] Dang lang nghe tren " << ipAddress << ":" << port << std::endl;
    
    // Thread chấp nhận kết nối
    threadPool->enqueue([this]() {
        while (isRunning) {
            // Chấp nhận kết nối mới
            SOCKET clientSocket = accept(listenSocket, NULL, NULL);
            if (clientSocket == INVALID_SOCKET) {
                if (isRunning) {
                    std::cerr << "[ERROR] accept failed: " << WSAGetLastError() << std::endl;
                }
                continue;
            }
            
            // Xử lý kết nối mới
            handleNewConnection(clientSocket);
        }
    });
    
    return true;
}

void Server::handleNewConnection(SOCKET clientSocket) {
    std::lock_guard<std::mutex> lock(clientsMutex);
    
    // Tạo client mới
    int clientId = nextClientId++;
    auto client = std::make_unique<Client>(clientSocket, clientId);
    
    // Thêm vào message handler
    messageHandler->addClient(client.get());
    
    // Thêm vào danh sách clients
    clients.push_back(std::move(client));
    
    // Gửi thông báo chào mừng
    Client* newClient = clients.back().get();
    std::string welcomeMsg = "[SERVER] Chao mung den voi phong chat! Ban la " + 
                            newClient->getUsername() + " (ID: " + std::to_string(clientId) + ")\n" +
                            "[SERVER] Su dung /help de xem cac lenh\n";
    newClient->sendMessage(welcomeMsg);
    
    // Thông báo client mới đến mọi người
    std::string joinMsg = "[SERVER] " + newClient->getUsername() + " da ket noi!\n";
    messageHandler->broadcastMessage(joinMsg, newClient);
    
    std::cout << "[SERVER] " << newClient->getUsername() << " da ket noi. Tong so client: " 
              << clients.size() << std::endl;
    
    // Xử lý giao tiếp với client trong thread riêng
    threadPool->enqueue([this, clientPtr = clients.back().get()]() {
        handleClientCommunication(clientPtr);
    });
}

void Server::handleClientCommunication(Client* client) {
    while (isRunning && client->getIsConnected()) {
        std::string message = client->receiveMessage();
        
        if (message.empty()) {
            break; // Client đã ngắt kết nối
        }
        
        // Xử lý lệnh /quit
        if (message.find("/quit") == 0) {
            break;
        }
        
        // Xử lý tin nhắn
        std::string response = messageHandler->processMessage(client, message);
        
        // Gửi phản hồi cho client (nếu có)
        if (!response.empty()) {
            client->sendMessage(response);
        }
    }
    
    // Client đã ngắt kết nối
    std::lock_guard<std::mutex> lock(clientsMutex);
    
    // Thông báo client thoát
    std::string leaveMsg = "[SERVER] " + client->getUsername() + " da roi khoi phong chat.\n";
    messageHandler->broadcastMessage(leaveMsg, client);
    
    // Xóa khỏi message handler
    messageHandler->removeClient(client);
    
    // Đóng kết nối
    client->disconnect();
    
    // Xóa khỏi danh sách clients
    auto it = std::find_if(clients.begin(), clients.end(),
        [client](const std::unique_ptr<Client>& c) {
            return c.get() == client;
        });
    
    if (it != clients.end()) {
        clients.erase(it);
    }
    
    std::cout << "[SERVER] " << client->getUsername() << " da ngat ket noi. Client con lai: " 
              << clients.size() << std::endl;
}

void Server::stop() {
    if (!isRunning) return;
    
    std::cout << "[SERVER] Dang dong server..." << std::endl;
    isRunning = false;
    
    // Đóng socket lắng nghe
    if (listenSocket != INVALID_SOCKET) {
        closesocket(listenSocket);
        listenSocket = INVALID_SOCKET;
    }
    
    // Đóng tất cả client connections
    {
        std::lock_guard<std::mutex> lock(clientsMutex);
        std::string shutdownMsg = "[SERVER] Server dang dong...\n";
        for (auto& client : clients) {
            if (client->getIsConnected()) {
                client->sendMessage(shutdownMsg);
                client->disconnect();
            }
        }
        clients.clear();
    }
    
    // Dừng thread pool
    if (threadPool) {
        threadPool->shutdown();
    }
    
    // Cleanup Winsock
    cleanup();
    
    std::cout << "[SERVER] Server da dong." << std::endl;
}

void Server::cleanup() {
    WSACleanup();
}

bool Server::getIsRunning() const {
    return isRunning;
}

std::string Server::getIpAddress() const {
    return ipAddress;
}

std::string Server::getPort() const {
    return port;
}

int Server::getClientCount() const {
   // std::lock_guard<std::mutex> lock(clientsMutex);
    return static_cast<int>(clients.size());
}

void Server::printServerStats() const {
    std::cout << "\n=== THONG KE SERVER ===" << std::endl;
    std::cout << "Dia chi: " << ipAddress << ":" << port << std::endl;
    std::cout << "Trang thai: " << (isRunning ? "Dang chay" : "Da dung") << std::endl;
    std::cout << "So luong client: " << getClientCount() << std::endl;
    std::cout << "======================\n" << std::endl;
}

void Server::processServerCommand(const std::string& command) {
    if (command == "status") {
        printServerStats();
    }
    else if (command == "clients") {
        std::lock_guard<std::mutex> lock(clientsMutex);
        std::cout << "\n=== DANH SACH CLIENT ===" << std::endl;
        auto clientList = messageHandler->getClientList();
        for (const auto& clientInfo : clientList) {
            std::cout << clientInfo << std::endl;
        }
        std::cout << "========================\n" << std::endl;
    }
    else if (command.substr(0, 9) == "broadcast ") {
        std::string msg = command.substr(9);
        std::string serverMsg = "[SERVER]: " + msg + "\n";
        messageHandler->broadcastMessage(serverMsg);
        std::cout << "[SERVER] Da gui broadcast: " << msg << std::endl;
    }
    else if (command == "help") {
        std::cout << "\n=== CAC LENH SERVER ===" << std::endl;
        std::cout << "status    - Hien thi trang thai server" << std::endl;
        std::cout << "clients   - Hien thi danh sach client" << std::endl;
        std::cout << "broadcast - Gui tin nhan den tat ca client" << std::endl;
        std::cout << "help      - Hien thi tro giup" << std::endl;
        std::cout << "exit      - Dong server" << std::endl;
        std::cout << "=======================\n" << std::endl;
    }
    else if (command != "exit") {
        std::cout << "[SERVER] Lenh khong hop le. Go 'help' de xem cac lenh." << std::endl;
    }
}