@@ FILE: CLICHATROOM/network.cpp
#include "network.h"
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <optional>
#include <cstring>
#include <stdexcept>
#include <vector>

namespace {
    bool SendAll(Socket sock, const char* data, size_t len) {
        size_t sent = 0;
        while (sent < len) {
            ssize_t n = ::send(sock, data + sent, len - sent, 0);
            if (n <= 0) {
                return false;
            }
            sent += static_cast<size_t>(n);
        }
        return true;
    }
    bool RecvAll(Socket sock, char* data, size_t len) {
        size_t recvd = 0;
        while (recvd < len) {
            ssize_t n = ::recv(sock, data + recvd, len - recvd, 0);
            if (n == 0) {
                // connection closed
                return false;
            }
            if (n < 0) {
                return false;
            }
            recvd += static_cast<size_t>(n);
        }
        return true;
    }
}

namespace NetworkLayer {

std::vector<char> Serialize(const Message &msg) {
    std::vector<char> buffer;
    auto write_int32 = [&buffer](int32_t v) {
        int32_t netv = htonl(v);
        const char* bytes = reinterpret_cast<const char*>(&netv);
        buffer.insert(buffer.end(), bytes, bytes + 4);
    };
    auto write_int64 = [&buffer](int64_t v) {
        uint64_t uv = static_cast<uint64_t>(v);
        for (int i = 7; i >= 0; --i) {
            unsigned char byte = static_cast<unsigned char>((uv >> (i * 8)) & 0xFFu);
            buffer.push_back(static_cast<char>(byte));
        }
    };
    auto write_string = [&buffer, &write_int32](const std::string& s) {
        int32_t len = static_cast<int32_t>(s.size());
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
    auto read_int32 = [&data, &pos]() -> int32_t {
        if (pos + 4 > data.size()) {
            throw std::runtime_error("Deserialize: truncated int32");
        }
        int32_t netv;
        std::memcpy(&netv, &data[pos], 4);
        pos += 4;
        return ntohl(netv);
    };
    auto read_int64 = [&data, &pos]() -> int64_t {
        if (pos + 8 > data.size()) {
            throw std::runtime_error("Deserialize: truncated int64");
        }
        uint64_t uv = 0;
        for (int i = 0; i < 8; ++i) {
            uv = (uv << 8) | static_cast<unsigned char>(data[pos + i]);
        }
        pos += 8;
        return static_cast<int64_t>(uv);
    };
    auto read_string = [&data, &pos, &read_int32]() -> std::string {
        int32_t len = read_int32();
        if (len < 0 || pos + static_cast<size_t>(len) > data.size()) {
            throw std::runtime_error("Deserialize: invalid string length");
        }
        std::string s(data.begin() + pos, data.begin() + pos + len);
        pos += static_cast<size_t>(len);
        return s;
    };

    Message msg{};
    int32_t type_i32 = read_int32();
    msg.type = static_cast<MessageType>(type_i32);
    msg.timestamp = read_int64();
    msg.sender_username = read_string();
    msg.target_username = read_string();
    msg.content = read_string();
    return msg;
}

Socket StartServer(int listen_port) {
    Socket server_socket = ::socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket < 0) {
        throw std::runtime_error("Failed to create socket");
    }
    int opt = 1;
    ::setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(static_cast<uint16_t>(listen_port));
    if (::bind(server_socket, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        ::close(server_socket);
        throw std::runtime_error("Bind failed");
    }
    if (::listen(server_socket, 16) < 0) {
        ::close(server_socket);
        throw std::runtime_error("Listen failed");
    }
    return server_socket;
}

Socket Accept(Socket server_socket) {
    sockaddr_in cliaddr{};
    socklen_t len = sizeof(cliaddr);
    Socket client_socket = ::accept(server_socket, reinterpret_cast<sockaddr*>(&cliaddr), &len);
    return client_socket;
}

Socket Connect(const std::string &server_host, int server_port) {
    Socket client_socket = ::socket(AF_INET, SOCK_STREAM, 0);
    if (client_socket < 0) {
        throw std::runtime_error("Failed to create socket");
    }
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(static_cast<uint16_t>(server_port));
    if (::inet_pton(AF_INET, server_host.c_str(), &addr.sin_addr) <= 0) {
        ::close(client_socket);
        throw std::runtime_error("Invalid server host");
    }
    if (::connect(client_socket, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        ::close(client_socket);
        throw std::runtime_error("Connect failed");
    }
    return client_socket;
}

bool SendMessage(Socket sock, const Message &msg) {
    std::vector<char> serialized = Serialize(msg);
    int32_t len = static_cast<int32_t>(serialized.size());
    int32_t netlen = htonl(len);
    if (!SendAll(sock, reinterpret_cast<const char*>(&netlen), sizeof(netlen))) {
        return false;
    }
    if (serialized.empty()) {
        return true;
    }
    return SendAll(sock, serialized.data(), serialized.size());
}

std::optional<Message> ReceiveMessage(Socket sock) {
    int32_t netlen = 0;
    if (!RecvAll(sock, reinterpret_cast<char*>(&netlen), sizeof(netlen))) {
        return std::nullopt;
    }
    int32_t len = ntohl(netlen);
    if (len < 0) {
        return std::nullopt;
    }
    std::vector<char> serialized;
    serialized.resize(static_cast<size_t>(len));
    if (len > 0) {
        if (!RecvAll(sock, serialized.data(), static_cast<size_t>(len))) {
            return std::nullopt;
        }
    }
    try {
        Message msg = Deserialize(serialized);
        return msg;
    } catch (...) {
        return std::nullopt;
    }
}

void Close(Socket sock) {
    if (sock >= 0) {
        ::close(sock);
    }
}

}

@@ FILE: CLICHATROOM/services.cpp
#include "services.h"
#include <sstream>
#include <algorithm>

namespace {
    std::unordered_map<std::string, std::pair<User, Socket>> g_users;
    std::mutex g_mutex;
    std::string current_log_file = "chat_history.log";
}

namespace UserManager {

std::optional<User> Authenticate(Socket client_socket) {
    int retries = 0;
    const int N = 3;
    Message prompt{};
    std::optional<Message> reply;
    std::string username;
    bool is_unique = false;
    User user{};
    while (retries < N) {
        prompt = Message{
            MessageType::COMMAND_RESPONSE,
            NowEpochMs(),
            "Server",
            "",
            "ENTER_USERNAME"
        };
        NetworkLayer::SendMessage(client_socket, prompt);
        reply = NetworkLayer::ReceiveMessage(client_socket);
        if (!reply.has_value()) {
            return std::nullopt;
        }
        username = reply->content;
        is_unique = UserManager::CheckUniqueness(username);
        if (is_unique) {
            user.id = client_socket;
            user.username = username;
            user.connected = true;
            user.joined_at = NowEpochMs();
            UserManager::AddUser(user, client_socket);
            prompt = Message{
                MessageType::COMMAND_RESPONSE,
                NowEpochMs(),
                "Server",
                "",
                "USERNAME_ACCEPTED"
            };
            NetworkLayer::SendMessage(client_socket, prompt);
            return user;
        } else {
            prompt = Message{
                MessageType::COMMAND_RESPONSE,
                NowEpochMs(),
                "Server",
                "",
                "USERNAME_TAKEN"
            };
            NetworkLayer::SendMessage(client_socket, prompt);
        }
        retries = retries + 1;
    }
    prompt = Message{
        MessageType::COMMAND_RESPONSE,
        NowEpochMs(),
        "Server",
        "",
        "AUTH_FAILED"
    };
    NetworkLayer::SendMessage(client_socket, prompt);
    return std::nullopt;
}

void AddUser(const User& user, Socket client_socket) {
    std::lock_guard<std::mutex> lock(g_mutex);
    g_users[user.username] = std::make_pair(user, client_socket);
}

void RemoveUser(const std::string& username) {
    std::lock_guard<std::mutex> lock(g_mutex);
    g_users.erase(username);
}

bool CheckUniqueness(const std::string& username) {
    std::lock_guard<std::mutex> lock(g_mutex);
    return g_users.find(username) == g_users.end();
}

Socket GetSocket(const std::string& username) {
    std::lock_guard<std::mutex> lock(g_mutex);
    auto it = g_users.find(username);
    if (it != g_users.end()) {
        return it->second.second;
    }
    return -1;
}

std::vector<std::string> GetAllUsernames() {
    std::lock_guard<std::mutex> lock(g_mutex);
    std::vector<std::string> names;
    names.reserve(g_users.size());
    for (const auto& kv : g_users) {
        names.push_back(kv.first);
    }
    return names;
}

void ForEachUserSocket(const std::function<void(Socket)>& callback) {
    std::vector<Socket> sockets;
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        sockets.reserve(g_users.size());
        for (const auto& kv : g_users) {
            sockets.push_back(kv.second.second);
        }
    }
    for (Socket s : sockets) {
        callback(s);
    }
}

}

namespace {
    std::string Join(const std::vector<std::string>& items, const std::string& delim) {
        std::ostringstream oss;
        for (size_t i = 0; i < items.size(); ++i) {
            if (i > 0) oss << delim;
            oss << items[i];
        }
        return oss.str();
    }
}

namespace CommandProcessor {

std::string Process(const Message& msg, Socket client_socket) {
    std::vector<std::string> names;
    std::string content;
    Message resp{}, ack{}, err{};
    if (msg.type == MessageType::USER_LIST_REQUEST) {
        names = UserManager::GetAllUsernames();
        content = Join(names, ",");
        resp = Message{
            MessageType::USER_LIST_RESPONSE,
            NowEpochMs(),
            "Server",
            "",
            content
        };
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
        ack = Message{
            MessageType::COMMAND_RESPONSE,
            NowEpochMs(),
            "Server",
            "",
            "GOODBYE"
        };
        NetworkLayer::SendMessage(client_socket, ack);
        return "DISCONNECT";
    } else {
        err = Message{
            MessageType::COMMAND_RESPONSE,
            NowEpochMs(),
            "Server",
            "",
            "UNKNOWN_COMMAND"
        };
        NetworkLayer::SendMessage(client_socket, err);
        return "CONTINUE";
    }
}

}

namespace MessageRouter {

void BroadcastPublic(const Message& msg) {
    std::vector<Socket> sockets = MessageRouter::CollectAllSockets();
    for (Socket s : sockets) {
        NetworkLayer::SendMessage(s, msg);
    }
}

void SendPrivate(const Message& msg) {
    Socket target_socket = UserManager::GetSocket(msg.target_username);
    if (target_socket != -1) {
        NetworkLayer::SendMessage(target_socket, msg);
    } else {
        Message notify{
            MessageType::COMMAND_RESPONSE,
            NowEpochMs(),
            "Server",
            "",
            std::string("USER_NOT_FOUND:") + msg.target_username
        };
        Socket sender_socket = UserManager::GetSocket(msg.sender_username);
        if (sender_socket != -1) {
            NetworkLayer::SendMessage(sender_socket, notify);
        }
    }
}

std::vector<Socket> CollectAllSockets() {
    std::vector<Socket> sockets;
    UserManager::ForEachUserSocket([&sockets](Socket s) { sockets.push_back(s); });
    return sockets;
}

}

namespace AnnouncementService {

void Broadcast(const std::string& text) {
    Message msg{
        MessageType::SYSTEM_ANNOUNCEMENT,
        NowEpochMs(),
        "Server",
        "",
        text
    };
    MessageRouter::BroadcastPublic(msg);
    LoggingService::LogFromMessage(msg);
}

}

namespace LoggingService {

void Initialize(const std::string& log_file_name) {
    current_log_file = log_file_name;
    File::OpenAppend(current_log_file);
}

void LogFromMessage(const Message& msg) {
    LogEntry entry{
        msg.timestamp,
        msg.type,
        msg.sender_username,
        msg.target_username,
        msg.content
    };
    LoggingService::Write(entry);
}

void LogSystem(const std::string& text) {
    LogEntry entry{
        NowEpochMs(),
        MessageType::SYSTEM_ANNOUNCEMENT,
        "Server",
        "",
        text
    };
    LoggingService::Write(entry);
}

void Write(const LogEntry& entry) {
    std::ostringstream oss;
    oss << entry.timestamp << "|"
        << static_cast<int>(entry.event_type) << "|"
        << entry.actor << "|"
        << entry.target << "|"
        << entry.content;
    File::AppendLine(current_log_file, oss.str());
}

}

@@ FILE: CLICHATROOM/server.cpp
#include <iostream>
#include <string>
#include <cstdlib>
#include <csignal>
#include <pthread.h>
#include <memory>
#include <atomic>
#include "common.h"
#include "network.h"
#include "services.h"
static Socket g_server_socket = -1;
extern "C" void GracefulShutdownHandler(int signo);

namespace ClientHandler {
void ServeClient(Socket client_socket) {
    std::optional<User> user_opt = UserManager::Authenticate(client_socket);
    if (!user_opt.has_value()) {
        NetworkLayer::Close(client_socket);
        return;
    }
    User user = *user_opt;

    Message joinMsg{
        MessageType::USER_JOINED,
        NowEpochMs(),
        user.username,
        "",
        user.username + std::string(" joined")
    };
    MessageRouter::BroadcastPublic(joinMsg);
    LoggingService::LogFromMessage(joinMsg);

    while (user.connected) {
        std::optional<Message> incoming_opt = NetworkLayer::ReceiveMessage(client_socket);
        if (!incoming_opt.has_value()) {
            break;
        } else {
            Message incoming = *incoming_opt;
            incoming.sender_username = user.username;
            if (incoming.timestamp == 0) {
                incoming.timestamp = NowEpochMs();
            }
            std::string result = CommandProcessor::Process(incoming, client_socket);
            if (result == "DISCONNECT") {
                break;
            }
        }
    }

    UserManager::RemoveUser(user.username);
    Message leaveMsg{
        MessageType::USER_LEFT,
        NowEpochMs(),
        user.username,
        "",
        user.username + std::string(" left")
    };
    MessageRouter::BroadcastPublic(leaveMsg);
    LoggingService::LogFromMessage(leaveMsg);
    NetworkLayer::Close(client_socket);
}
}

namespace {
    struct ClientThreadArg {
        Socket sock;
    };
    void* ClientThread(void* arg) {
        std::unique_ptr<ClientThreadArg> p(static_cast<ClientThreadArg*>(arg));
        ClientHandler::ServeClient(p->sock);
        return nullptr;
    }
}

namespace ConnectionManager {

void Run(Socket server_socket) {
    while (true) {
        Socket client_socket = NetworkLayer::Accept(server_socket);
        if (client_socket >= 0) {
            auto* arg = new ClientThreadArg{client_socket};
            pthread_t tid;
            if (pthread_create(&tid, nullptr, ClientThread, arg) == 0) {
                pthread_detach(tid);
            } else {
                delete arg;
                LoggingService::LogSystem("Accept succeeded but thread spawn failed");
                NetworkLayer::Close(client_socket);
            }
        } else {
            LoggingService::LogSystem("Accept failed");
        }
    }
}

void ShutdownAll() {
    AnnouncementService::Broadcast("Server is shutting down");
    UserManager::ForEachUserSocket([](Socket s) { NetworkLayer::Close(s); });
    LoggingService::LogSystem("Server shutdown broadcasted");
}

}

extern "C" void GracefulShutdownHandler(int signo) {
    (void)signo;
    ConnectionManager::ShutdownAll();
    std::exit(0);
}

#ifndef TEST_BUILD
static void StartServerMain(int port) {
    LoggingService::Initialize("chat_history.log");
    g_server_socket = NetworkLayer::StartServer(port);
    AnnouncementService::Broadcast("Welcome to the chat room!");
    std::signal(SIGINT, GracefulShutdownHandler);
    ConnectionManager::Run(g_server_socket);
}
int main(int argc, char** argv) {
    std::signal(SIGPIPE, SIG_IGN);
    int port = 12345; // default
    if (argc >= 2) {
        try {
            port = std::stoi(argv[1]);
        } catch (...) {
            std::cerr << "Invalid port argument, using default 12345\n";
        }
    }
    StartServerMain(port);
    return 0;
}
#endif 

@@ FILE: CLICHATROOM/client.cpp
#include <iostream>
#include <string>
#include <pthread.h>
#include <csignal>
#include <optional>
#include <cstdlib>
#include "common.h"
#include "network.h"
#include "console.h"

#ifndef TEST_BUILD
namespace Console {
    std::string ReadLine() {
        std::string line;
        if (!std::getline(std::cin, line)) {
            return "";
        }
        return line;
    }
    void Print(const std::string &s) {
        std::cout << s << std::endl;
    }
}
int main(int argc, char** argv) {
    std::string host = "127.0.0.1";
    int port = 12345;
    if (argc >= 2) {
        host = argv[1];
    }
    if (argc >= 3) {
        try {
            port = std::stoi(argv[2]);
        } catch (...) {
            std::cerr << "Invalid port argument, using default 12345\n";
        }
    }
    ClientCLI::RunClient(host, port);
    return 0;
}
#endif

namespace {
    bool StartsWith(const std::string& s, const std::string& prefix) {
        return s.size() >= prefix.size() && s.compare(0, prefix.size(), prefix) == 0;
    }
    std::string ParseBetween(const std::string& s, const std::string& start, const std::string& endDelim) {
        if (!StartsWith(s, start)) return "";
        size_t pos = start.size();
        size_t space = s.find(endDelim, pos);
        if (space == std::string::npos) {
            return s.substr(pos);
        }
        return s.substr(pos, space - pos);
    }
    std::string RemainderAfterFirstSpace(const std::string& s) {
        size_t space = s.find(' ');
        if (space == std::string::npos) return "";
        return s.substr(space + 1);
    }
    struct RecvThreadArg {
        Socket sock;
    };
    void* RecvThread(void* arg) {
        std::unique_ptr<RecvThreadArg> p(static_cast<RecvThreadArg*>(arg));
        ClientCLI::ReceiveLoop(p->sock);
        return nullptr;
    }
}

namespace ClientCLI {

void RunClient(const std::string& server_host, int server_port) {
    Socket socket = NetworkLayer::Connect(server_host, server_port);
    std::optional<Message> prompt;
    std::string username;
    while (true) {
        prompt = NetworkLayer::ReceiveMessage(socket);
        if (!prompt.has_value()) {
            Console::Print("Connection closed during authentication.");
            NetworkLayer::Close(socket);
            return;
        }
        if (prompt->content == "ENTER_USERNAME") {
            Console::Print("Please enter your username:");
            username = Console::ReadLine();
            NetworkLayer::SendMessage(socket, Message{
                MessageType::COMMAND_RESPONSE,
                NowEpochMs(),
                "",
                "",
                username
            });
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
    auto* arg = new RecvThreadArg{socket};
    pthread_t tid;
    if (pthread_create(&tid, nullptr, RecvThread, arg) == 0) {
        pthread_detach(tid);
    } else {
        delete arg;
        Console::Print("Failed to start receive thread.");
    }
    ClientCLI::InputLoop(socket);
}

void ReceiveLoop(Socket socket) {
    std::optional<Message> msg;
    while (true) {
        msg = NetworkLayer::ReceiveMessage(socket);
        if (!msg.has_value()) {
            Console::Print("Disconnected from server.");
            return;
        }
        if (msg->type == MessageType::COMMAND_RESPONSE && msg->content == "GOODBYE") {
            return;
        } else {
            if (msg->type == MessageType::USER_LIST_RESPONSE) {
                Console::Print(std::string("Online: ") + msg->content);
            } else if (msg->type == MessageType::SYSTEM_ANNOUNCEMENT) {
                Console::Print(std::string("[SERVER] ") + msg->content);
            } else if (msg->type == MessageType::PRIVATE_MESSAGE) {
                Console::Print(std::string("[PM from ") + msg->sender_username + "] " + msg->content);
            } else if (msg->type == MessageType::PUBLIC_MESSAGE) {
                Console::Print(msg->sender_username + std::string(": ") + msg->content);
            } else {
                Console::Print(std::string("[Info] ") + msg->content);
            }
        }
    }
}

void InputLoop(Socket socket) {
    std::string line;
    std::string target;
    std::string body;
    while (true) {
        line = Console::ReadLine();
        if (line.empty()) {
            continue;
        }
        if (line == "/bye") {
            NetworkLayer::SendMessage(socket, Message{
                MessageType::COMMAND_RESPONSE,
                NowEpochMs(),
                "",
                "",
                "BYE"
            });
            NetworkLayer::Close(socket);
            return;
        } else if (line == "/list") {
            NetworkLayer::SendMessage(socket, Message{
                MessageType::USER_LIST_REQUEST,
                NowEpochMs(),
                "",
                "",
                ""
            });
        } else if (StartsWith(line, "@")) {
            target = ParseBetween(line, "@", " ");
            body = RemainderAfterFirstSpace(line);
            NetworkLayer::SendMessage(socket, Message{
                MessageType::PRIVATE_MESSAGE,
                NowEpochMs(),
                "",
                target,
                body
            });
        } else {
            NetworkLayer::SendMessage(socket, Message{
                MessageType::PUBLIC_MESSAGE,
                NowEpochMs(),
                "",
                "",
                line
            });
        }
    }
}

}
