```cpp
#include "network.h"
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <optional>
#include <cstring>
#include <stdexcept>
#include <vector>

namespace NetworkLayer {

std::vector<char> Serialize(const Message &msg) {
    std::vector<char> buffer;
    
    auto write_int32 = [&buffer](int32_t v) {
        int32_t netv = htonl(v);
        char bytes[4];
        std::memcpy(bytes, &netv, 4);
        buffer.insert(buffer.end(), bytes, bytes + 4);
    };
    
    auto write_int64 = [&buffer](int64_t v) {
        uint64_t uv = static_cast<uint64_t>(v);
        for (int i = 7; i >= 0; --i) {
            char byte = static_cast<char>((uv >> (i * 8)) & 0xFF);
            buffer.push_back(byte);
        }
    };
    
    auto write_string = [&buffer, &write_int32](const std::string &s) {
        int32_t len = static_cast<int32_t>(s.length());
        write_int32(len);
        buffer.insert(buffer.end(), s.begin(), s.end());
    };
    
    write_int32(static_cast<int32_t>(msg.type));
    write_int64(msg.timestamp);
    write_string(msg.sender_username);
    write_string(msg.target_username);
    write_string(msg.content);
    
    return buffer;
}

Message Deserialize(const std::vector<char> &data) {
    size_t pos = 0;
    
    auto read_int32 = [&data, &pos](int32_t &out) {
        if (pos + 4 > data.size()) {
            throw std::runtime_error("Deserialize: truncated int32");
        }
        int32_t netv;
        std::memcpy(&netv, &data[pos], 4);
        pos += 4;
        out = ntohl(netv);
    };
    
    auto read_int64 = [&data, &pos](int64_t &out) {
        if (pos + 8 > data.size()) {
            throw std::runtime_error("Deserialize: truncated int64");
        }
        uint64_t uv = 0;
        for (int i = 0; i < 8; ++i) {
            uv = (uv << 8) | static_cast<unsigned char>(data[pos + i]);
        }
        pos += 8;
        out = static_cast<int64_t>(uv);
    };
    
    auto read_string = [&data, &pos, &read_int32](std::string &out) {
        int32_t len;
        read_int32(len);
        if (len < 0 || pos + len > data.size()) {
            throw std::runtime_error("Deserialize: invalid string length");
        }
        out.assign(&data[pos], len);
        pos += len;
    };
    
    Message msg;
    int32_t type_i32;
    read_int32(type_i32);
    msg.type = static_cast<MessageType>(type_i32);
    read_int64(msg.timestamp);
    read_string(msg.sender_username);
    read_string(msg.target_username);
    read_string(msg.content);
    
    return msg;
}

Socket StartServer(int listen_port) {
    int server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket < 0) {
        throw std::runtime_error("Failed to create socket");
    }
    
    int opt = 1;
    if (setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        close(server_socket);
        throw std::runtime_error("Failed to set socket options");
    }
    
    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(listen_port);
    
    if (bind(server_socket, reinterpret_cast<sockaddr*>(&server_addr), sizeof(server_addr)) < 0) {
        close(server_socket);
        throw std::runtime_error("Failed to bind socket");
    }
    
    if (listen(server_socket, 10) < 0) {
        close(server_socket);
        throw std::runtime_error("Failed to listen on socket");
    }
    
    return server_socket;
}

Socket Accept(Socket server_socket) {
    sockaddr_in client_addr{};
    socklen_t client_len = sizeof(client_addr);
    int client_socket = accept(server_socket, reinterpret_cast<sockaddr*>(&client_addr), &client_len);
    if (client_socket < 0) {
        throw std::runtime_error("Failed to accept connection");
    }
    return client_socket;
}

Socket Connect(const std::string &server_host, int server_port) {
    int client_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (client_socket < 0) {
        throw std::runtime_error("Failed to create socket");
    }
    
    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(server_port);
    
    if (inet_pton(AF_INET, server_host.c_str(), &server_addr.sin_addr) <= 0) {
        close(client_socket);
        throw std::runtime_error("Invalid server address");
    }
    
    if (connect(client_socket, reinterpret_cast<sockaddr*>(&server_addr), sizeof(server_addr)) < 0) {
        close(client_socket);
        throw std::runtime_error("Failed to connect to server");
    }
    
    return client_socket;
}

bool SendMessage(Socket socket, const Message &message) {
    std::vector<char> serialized = Serialize(message);
    
    size_t total_sent = 0;
    while (total_sent < serialized.size()) {
        ssize_t sent = send(socket, serialized.data() + total_sent, serialized.size() - total_sent, 0);
        if (sent < 0) {
            return false;
        }
        total_sent += sent;
    }
    
    return true;
}

std::optional<Message> ReceiveMessage(Socket socket) {
    std::vector<char> buffer(4096);
    ssize_t received = recv(socket, buffer.data(), buffer.size(), 0);
    
    if (received <= 0) {
        return std::nullopt;
    }
    
    buffer.resize(received);
    try {
        Message msg = Deserialize(buffer);
        return msg;
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

void Close(Socket socket) {
    close(socket);
}

}
```
```cpp
#include "services.h"
#include <sstream>
#include <algorithm>

namespace {

struct UserSocketPair {
    User user;
    Socket socket;
};

std::unordered_map<std::string, UserSocketPair> InternalMap;
std::mutex g_user_map_mutex;

}

namespace UserManager {

std::optional<User> Authenticate(Socket client_socket) {
    const int N = 3;
    int retries = 0;
    
    while (retries < N) {
        Message prompt;
        prompt.type = MessageType::COMMAND_RESPONSE;
        prompt.timestamp = NowEpochMs();
        prompt.sender_username = "Server";
        prompt.target_username = "";
        prompt.content = "ENTER_USERNAME";
        
        if (!NetworkLayer::SendMessage(client_socket, prompt)) {
            return std::nullopt;
        }
        
        auto reply = NetworkLayer::ReceiveMessage(client_socket);
        if (!reply.has_value()) {
            return std::nullopt;
        }
        
        std::string username = reply->content;
        bool is_unique = CheckUniqueness(username);
        
        if (is_unique) {
            User user;
            user.id = client_socket;
            user.username = username;
            user.connected = true;
            user.joined_at = NowEpochMs();
            
            AddUser(user, client_socket);
            
            prompt.type = MessageType::COMMAND_RESPONSE;
            prompt.timestamp = NowEpochMs();
            prompt.sender_username = "Server";
            prompt.target_username = "";
            prompt.content = "USERNAME_ACCEPTED";
            NetworkLayer::SendMessage(client_socket, prompt);
            
            return user;
        } else {
            prompt.type = MessageType::COMMAND_RESPONSE;
            prompt.timestamp = NowEpochMs();
            prompt.sender_username = "Server";
            prompt.target_username = "";
            prompt.content = "USERNAME_TAKEN";
            NetworkLayer::SendMessage(client_socket, prompt);
        }
        
        retries++;
    }
    
    Message prompt;
    prompt.type = MessageType::COMMAND_RESPONSE;
    prompt.timestamp = NowEpochMs();
    prompt.sender_username = "Server";
    prompt.target_username = "";
    prompt.content = "AUTH_FAILED";
    NetworkLayer::SendMessage(client_socket, prompt);
    
    return std::nullopt;
}

void AddUser(const User& user, Socket client_socket) {
    std::lock_guard<std::mutex> lock(g_user_map_mutex);
    InternalMap[user.username] = UserSocketPair{user, client_socket};
}

void RemoveUser(const std::string& username) {
    std::lock_guard<std::mutex> lock(g_user_map_mutex);
    InternalMap.erase(username);
}

bool CheckUniqueness(const std::string& username) {
    std::lock_guard<std::mutex> lock(g_user_map_mutex);
    return InternalMap.find(username) == InternalMap.end();
}

Socket GetSocket(const std::string& username) {
    std::lock_guard<std::mutex> lock(g_user_map_mutex);
    auto it = InternalMap.find(username);
    if (it != InternalMap.end()) {
        return it->second.socket;
    }
    return -1;
}

std::vector<std::string> GetAllUsernames() {
    std::lock_guard<std::mutex> lock(g_user_map_mutex);
    std::vector<std::string> names;
    for (const auto& pair : InternalMap) {
        names.push_back(pair.first);
    }
    return names;
}

void ForEachUserSocket(const std::function<void(Socket)>& callback) {
    std::lock_guard<std::mutex> lock(g_user_map_mutex);
    for (const auto& pair : InternalMap) {
        callback(pair.second.socket);
    }
}

}
```
```cpp
namespace CommandProcessor {

std::string Process(const Message& msg, Socket client_socket) {
    if (msg.type == MessageType::USER_LIST_REQUEST) {
        auto names = UserManager::GetAllUsernames();
        std::string content;
        for (size_t i = 0; i < names.size(); ++i) {
            if (i > 0) content += ",";
            content += names[i];
        }
        
        Message resp;
        resp.type = MessageType::USER_LIST_RESPONSE;
        resp.timestamp = NowEpochMs();
        resp.sender_username = "Server";
        resp.target_username = "";
        resp.content = content;
        
        NetworkLayer::SendMessage(client_socket, resp);
        LoggingService::LogFromMessage(resp);
        return "CONTINUE";
    } else if (msg.type == MessageType::PRIVATE_MESSAGE) {
        MessageRouter::SendPrivate(msg);
        LoggingService::LogFromMessage(msg);
        return "CONTINUE";
    } else if (msg.type == MessageType::PUBLIC_MESSAGE) {
        MessageRouter::BroadcastPublic(msg);
        LoggingService::LogFromMessage(msg);
        return "CONTINUE";
    } else if (msg.type == MessageType::COMMAND_RESPONSE && msg.content == "BYE") {
        Message ack;
        ack.type = MessageType::COMMAND_RESPONSE;
        ack.timestamp = NowEpochMs();
        ack.sender_username = "Server";
        ack.target_username = "";
        ack.content = "GOODBYE";
        
        NetworkLayer::SendMessage(client_socket, ack);
        return "DISCONNECT";
    } else {
        Message err;
        err.type = MessageType::COMMAND_RESPONSE;
        err.timestamp = NowEpochMs();
        err.sender_username = "Server";
        err.target_username = "";
        err.content = "UNKNOWN_COMMAND";
        
        NetworkLayer::SendMessage(client_socket, err);
        return "CONTINUE";
    }
}

}
```
```cpp
namespace MessageRouter {

void BroadcastPublic(const Message& msg) {
    auto sockets = CollectAllSockets();
    for (Socket s : sockets) {
        NetworkLayer::SendMessage(s, msg);
    }
}

void SendPrivate(const Message& msg) {
    Socket target_socket = UserManager::GetSocket(msg.target_username);
    if (target_socket != -1) {
        NetworkLayer::SendMessage(target_socket, msg);
    } else {
        Message notify;
        notify.type = MessageType::COMMAND_RESPONSE;
        notify.timestamp = NowEpochMs();
        notify.sender_username = "Server";
        notify.target_username = "";
        notify.content = "USER_NOT_FOUND:" + msg.target_username;

        Socket sender_socket = UserManager::GetSocket(msg.sender_username);
        if (sender_socket != -1) {
            NetworkLayer::SendMessage(sender_socket, notify);
        }
    }
}

std::vector<Socket> CollectAllSockets() {
    std::vector<Socket> sockets;
    UserManager::ForEachUserSocket([&sockets](Socket s) {
        sockets.push_back(s);
    });
    return sockets;
}

}
```
```cpp
namespace AnnouncementService {

void Broadcast(const std::string& text) {
    Message msg;
    msg.type = MessageType::SYSTEM_ANNOUNCEMENT;
    msg.timestamp = NowEpochMs();
    msg.sender_username = "Server";
    msg.target_username = "";
    msg.content = text;
    
    MessageRouter::BroadcastPublic(msg);
    LoggingService::LogFromMessage(msg);
}

}
```
```cpp
namespace {

std::string current_log_file = "chat_history.log";

std::string FormatLogEntry(const LogEntry& entry) {
    std::ostringstream oss;
    oss << entry.timestamp << ","
        << static_cast<int>(entry.event_type) << ","
        << entry.actor << ","
        << entry.target << ","
        << entry.content;
    return oss.str();
}

}

namespace LoggingService {

void Initialize(const std::string& log_file_name) {
    current_log_file = log_file_name;
    File::OpenAppend(current_log_file);
}

void LogFromMessage(const Message& msg) {
    LogEntry entry;
    entry.timestamp = msg.timestamp;
    entry.event_type = msg.type;
    entry.actor = msg.sender_username;
    entry.target = msg.target_username;
    entry.content = msg.content;
    Write(entry);
}

void LogSystem(const std::string& text) {
    LogEntry entry;
    entry.timestamp = NowEpochMs();
    entry.event_type = MessageType::SYSTEM_ANNOUNCEMENT;
    entry.actor = "Server";
    entry.target = "";
    entry.content = text;
    Write(entry);
}

void Write(const LogEntry& entry) {
    std::string line = FormatLogEntry(entry);
    File::AppendLine(current_log_file, line);
}

}
```
```cpp
namespace ClientHandler {

void ServeClient(Socket client_socket) {
    auto user = UserManager::Authenticate(client_socket);
    if (!user.has_value()) {
        NetworkLayer::Close(client_socket);
        return;
    }
    
    Message joinMsg;
    joinMsg.type = MessageType::USER_JOINED;
    joinMsg.timestamp = NowEpochMs();
    joinMsg.sender_username = user->username;
    joinMsg.target_username = "";
    joinMsg.content = user->username + " joined";
    
    MessageRouter::BroadcastPublic(joinMsg);
    LoggingService::LogFromMessage(joinMsg);
    
    while (user->connected) {
        auto incoming = NetworkLayer::ReceiveMessage(client_socket);
        if (!incoming.has_value()) {
            break;
        } else {
            incoming->sender_username = user->username;
            if (incoming->timestamp == 0) {
                incoming->timestamp = NowEpochMs();
            }
            
            std::string result = CommandProcessor::Process(*incoming, client_socket);
            if (result == "DISCONNECT") {
                break;
            }
        }
    }
    
    UserManager::RemoveUser(user->username);
    
    Message leaveMsg;
    leaveMsg.type = MessageType::USER_LEFT;
    leaveMsg.timestamp = NowEpochMs();
    leaveMsg.sender_username = user->username;
    leaveMsg.target_username = "";
    leaveMsg.content = user->username + " left";
    
    MessageRouter::BroadcastPublic(leaveMsg);
    LoggingService::LogFromMessage(leaveMsg);
    NetworkLayer::Close(client_socket);
}

}
```
```cpp
namespace ConnectionManager {

void Run(Socket server_socket) {
    while (true) {
        try {
            Socket client_socket = NetworkLayer::Accept(server_socket);
            if (client_socket != -1) {
                std::thread client_thread(ClientHandler::ServeClient, client_socket);
                client_thread.detach();
            } else {
                LoggingService::LogSystem("Accept failed");
            }
        } catch (const std::exception& e) {
            LoggingService::LogSystem(std::string("Accept error: ") + e.what());
        }
    }
}

void ShutdownAll() {
    AnnouncementService::Broadcast("Server is shutting down");
    UserManager::ForEachUserSocket([](Socket s) {
        NetworkLayer::Close(s);
    });
    LoggingService::LogSystem("Server shutdown broadcasted");
}

}
```
```cpp
static Socket g_server_socket = -1;

extern "C" void GracefulShutdownHandler(int signo) {
    ConnectionManager::ShutdownAll();
    if (g_server_socket != -1) {
        NetworkLayer::Close(g_server_socket);
    }
    std::exit(0);
}

static void StartServerMain(int port) {
    LoggingService::Initialize("chat_history.log");
    g_server_socket = NetworkLayer::StartServer(port);
    AnnouncementService::Broadcast("Welcome to the chat room!");
    std::signal(SIGINT, GracefulShutdownHandler);
    ConnectionManager::Run(g_server_socket);
}
```
```cpp
namespace ClientCLI {

void RunClient(const std::string& server_host, int server_port) {
    Socket socket;
    try {
        socket = NetworkLayer::Connect(server_host, server_port);
    } catch (const std::exception& e) {
        Console::Print("Failed to connect to server: " + std::string(e.what()));
        return;
    }
    
    while (true) {
        auto prompt = NetworkLayer::ReceiveMessage(socket);
        if (!prompt.has_value()) {
            Console::Print("Connection closed during authentication.");
            NetworkLayer::Close(socket);
            return;
        }
        
        if (prompt->content == "ENTER_USERNAME") {
            Console::Print("Please enter your username:");
            std::string username = Console::ReadLine();
            
            Message response;
            response.type = MessageType::COMMAND_RESPONSE;
            response.timestamp = NowEpochMs();
            response.sender_username = "";
            response.target_username = "";
            response.content = username;
            
            NetworkLayer::SendMessage(socket, response);
        } else if (prompt->content == "USERNAME_ACCEPTED") {
            break;
        } else if (prompt->content == "USERNAME_TAKEN") {
            Console::Print("Username taken. Try again.");
        } else if (prompt->content == "AUTH_FAILED") {
            Console::Print("Authentication failed.");
            NetworkLayer::Close(socket);
            return;
        } else {
            continue;
        }
    }
    
    std::thread receive_thread(ReceiveLoop, socket);
    InputLoop(socket);
    receive_thread.join();
}

void ReceiveLoop(Socket socket) {
    while (true) {
        auto msg = NetworkLayer::ReceiveMessage(socket);
        if (!msg.has_value()) {
            Console::Print("Disconnected from server.");
            return;
        }
        
        if (msg->type == MessageType::COMMAND_RESPONSE && msg->content == "GOODBYE") {
            return;
        } else {
            if (msg->type == MessageType::USER_LIST_RESPONSE) {
                Console::Print("Online: " + msg->content);
            } else if (msg->type == MessageType::SYSTEM_ANNOUNCEMENT) {
                Console::Print("[SERVER] " + msg->content);
            } else if (msg->type == MessageType::PRIVATE_MESSAGE) {
                Console::Print("[PM from " + msg->sender_username + "] " + msg->content);
            } else if (msg->type == MessageType::PUBLIC_MESSAGE) {
                Console::Print(msg->sender_username + ": " + msg->content);
            } else {
                Console::Print("[Info] " + msg->content);
            }
        }
    }
}

void InputLoop(Socket socket) {
    while (true) {
        std::string line = Console::ReadLine();
        if (line.empty()) {
            continue;
        }
        
        if (line == "/bye") {
            Message msg;
            msg.type = MessageType::COMMAND_RESPONSE;
            msg.timestamp = NowEpochMs();
            msg.sender_username = "";
            msg.target_username = "";
            msg.content = "BYE";
            
            NetworkLayer::SendMessage(socket, msg);
            NetworkLayer::Close(socket);
            return;
        } else if (line == "/list") {
            Message msg;
            msg.type = MessageType::USER_LIST_REQUEST;
            msg.timestamp = NowEpochMs();
            msg.sender_username = "";
            msg.target_username = "";
            msg.content = "";
            
            NetworkLayer::SendMessage(socket, msg);
        } else if (line[0] == '@') {
            size_t space_pos = line.find(' ');
            std::string target;
            std::string body;
            
            if (space_pos != std::string::npos) {
                target = line.substr(1, space_pos - 1);
                body = line.substr(space_pos + 1);
            } else {
                target = line.substr(1);
                body = "";
            }
            
            Message msg;
            msg.type = MessageType::PRIVATE_MESSAGE;
            msg.timestamp = NowEpochMs();
            msg.sender_username = "";
            msg.target_username = target;
            msg.content = body;
            
            NetworkLayer::SendMessage(socket, msg);
        } else {
            Message msg;
            msg.type = MessageType::PUBLIC_MESSAGE;
            msg.timestamp = NowEpochMs();
            msg.sender_username = "";
            msg.target_username = "";
            msg.content = line;
            
            NetworkLayer::SendMessage(socket, msg);
        }
    }
}

}
```
