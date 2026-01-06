#include "Client.h"
#include <iostream>

Client::Client(SOCKET clientSocket, int clientId) 
    : socket(clientSocket), id(clientId), isConnected(true) {
    username = "Client_" + std::to_string(clientId);
}

Client::~Client() {
    disconnect();
}

SOCKET Client::getSocket() const {
    return socket;
}

int Client::getId() const {
    return id;
}

std::string Client::getUsername() const {
    return username;
}

void Client::setUsername(const std::string& name) {
    username = name;
}

bool Client::getIsConnected() const {
    return isConnected;
}

void Client::setIsConnected(bool status) {
    isConnected = status;
}

bool Client::sendMessage(const std::string& message) {
    if (!isConnected || socket == INVALID_SOCKET) {
        return false;
    }
    
    int result = send(socket, message.c_str(), message.length(), 0);
    return result != SOCKET_ERROR;
}

std::string Client::receiveMessage() {
    if (!isConnected) {
        return "";
    }
    
    char buffer[1024];
    int bytesReceived = recv(socket, buffer, sizeof(buffer) - 1, 0);
    
    if (bytesReceived > 0) {
        buffer[bytesReceived] = '\0';
        return std::string(buffer);
    }
    else if (bytesReceived == 0) {
        isConnected = false;
        return "";
    }
    else {
        isConnected = false;
        return "";
    }
}

bool Client::ping() {
    if (!isConnected) return false;
    
    // Gửi ping message đơn giản
    return sendMessage("\n");
}

void Client::disconnect() {
    if (socket != INVALID_SOCKET) {
        closesocket(socket);
        socket = INVALID_SOCKET;
    }
    isConnected = false;
}