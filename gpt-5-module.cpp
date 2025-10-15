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
    static bool write_all(Socket sock, const char* buf, size_t len) {
        size_t sent = 0;
        while (sent < len) {
            ssize_t n = ::send(sock, buf + sent, len - sent, 0);
            if (n < 0) {
                if (errno == EINTR) continue;
                return false;
            }
            if (n == 0) {
                return false;
            }
            sent += static_cast<size_t>(n);
        }
        return true;
    }

    static bool read_exact(Socket sock, char* buf, size_t len) {
        size_t recvd = 0;
        while (recvd < len) {
            ssize_t n = ::recv(sock, buf + recvd, len - recvd, 0);
            if (n < 0) {
                if (errno == EINTR) continue;
                return false;
            }
            if (n == 0) {
                return false; // connection closed
            }
            recvd += static_cast<size_t>(n);
        }
        return true;
    }
}

namespace NetworkLayer {

std::vector<char> Serialize(const Message &msg) {
    std::vector<char> buffer;
    auto write_int32 = [&buffer](int v) {
        uint32_t netv = htonl(static_cast<uint32_t>(v));
        char bytes[4];
        std::memcpy(bytes, &netv, 4);
        buffer.insert(buffer.end(), bytes, bytes + 4);
    };
    auto write_int64 = [&buffer](long long v) {
        uint64_t uv = static_cast<uint64_t>(v);
        for (int i = 7; i >= 0; --i) {
            unsigned char byte = static_cast<unsigned char>((uv >> (i * 8)) & 0xFFu);
            buffer.push_back(static_cast<char>(byte));
        }
    };
    auto write_string = [&buffer, &write_int32](const std::string& s) {
        int len = static_cast<int>(s.size());
        write_int32(len);
        buffer.insert(buffer.end(), s.begin(), s.end());
    };

    write_int32(static_cast<int>(msg.type));
    write_int64(msg.timestamp);
    write_string(msg.sender_username);
    write_string(msg.target_username);
    write_string(msg.content);
    return buffer;
}

Message Deserialize(const std::vector<char> &data) {
    size_t pos = 0;

    auto read_int32 = [&data, &pos](int& out) {
        if (pos + 4 > data.size()) {
            throw std::runtime_error("Deserialize: truncated int32");
        }
        uint32_t netv = 0;
        std::memcpy(&netv, &data[pos], 4);
        pos += 4;
        out = static_cast<int>(ntohl(netv));
    };

    auto read_int64 = [&data, &pos](long long& out) {
        if (pos + 8 > data.size()) {
            throw std::runtime_error("Deserialize: truncated int64");
        }
        uint64_t uv = 0;
        for (int i = 0; i < 8; ++i) {
            uv = (uv << 8) | static_cast<unsigned char>(data[pos + i]);
        }
        pos += 8;
        out = static_cast<long long>(uv);
    };

    auto read_string = [&data, &pos, &read_int32](std::string& out) {
        int len = 0;
        read_int32(len);
        if (len < 0 || pos + static_cast<size_t>(len) > data.size()) {
            throw std::runtime_error("Deserialize: invalid string length");
        }
        out.assign(&data[pos], &data[pos + static_cast<size_t>(len)]);
        pos += static_cast<size_t>(len);
    };

    Message msg{};
    int type_i32 = 0;
    read_int32(type_i32);
    msg.type = static_cast<MessageType>(type_i32);
    read_int64(msg.timestamp);
    read_string(msg.sender_username);
    read_string(msg.target_username);
    read_string(msg.content);
    return msg;
}

Socket StartServer(int listen_port) {
    Socket server_socket = ::socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket < 0) {
        throw std::runtime_error("StartServer: failed to create socket");
    }

    int opt = 1;
    ::setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(static_cast<uint16_t>(listen_port));

    if (::bind(server_socket, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        ::close(server_socket);
        throw std::runtime_error("StartServer: bind failed");
    }
    if (::listen(server_socket, 64) < 0) {
        ::close(server_socket);
        throw std::runtime_error("StartServer: listen failed");
    }
    return server_socket;
}

Socket Accept(Socket server_socket) {
    Socket client_socket = ::accept(server_socket, nullptr, nullptr);
    if (client_socket < 0) {
        throw std::runtime_error("Accept: accept failed");
    }
    return client_socket;
}

Socket Connect(const std::string &server_host, int server_port) {
    Socket client_socket = ::socket(AF_INET, SOCK_STREAM, 0);
    if (client_socket < 0) {
        throw std::runtime_error("Connect: failed to create socket");
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(static_cast<uint16_t>(server_port));
    if (::inet_pton(AF_INET, server_host.c_str(), &addr.sin_addr) != 1) {
        ::close(client_socket);
        throw std::runtime_error("Connect: invalid server host address");
    }

    if (::connect(client_socket, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        ::close(client_socket);
        throw std::runtime_error("Connect: connect failed");
    }

    return client_socket;
}

bool SendMessage(Socket sock, const Message &message) {
    std::vector<char> serialized = Serialize(message);
    uint32_t len = static_cast<uint32_t>(serialized.size());
    uint32_t net_len = htonl(len);
    char lenbuf[4];
    std::memcpy(lenbuf, &net_len, 4);
    if (!write_all(sock, lenbuf, 4)) {
        return false;
    }
    if (len == 0) {
        return true;
    }
    return write_all(sock, serialized.data(), serialized.size());
}

std::optional<Message> ReceiveMessage(Socket sock) {
    char lenbuf[4];
    if (!read_exact(sock, lenbuf, 4)) {
        return std::nullopt;
    }
    uint32_t net_len = 0;
    std::memcpy(&net_len, lenbuf, 4);
    uint32_t len = ntohl(net_len);
    if (len == 0) {
        return std::nullopt;
    }
    std::vector<char> serialized(len);
    if (!read_exact(sock, serialized.data(), serialized.size())) {
        return std::nullopt;
    }
    Message msg = Deserialize(serialized);
    return msg;
}

void Close(Socket sock) {
    ::close(sock);
}

}
#include "services.h"
#include <sstream>
#include <algorithm>

namespace {
    static std::unordered_map<std::string, std::pair<User, Socket>> InternalMap;
    static std::mutex InternalMapMutex;

    static int GetSocketId(Socket s) {
        return s;
    }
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
        prompt = Message{};
        prompt.type = MessageType::COMMAND_RESPONSE;
        prompt.timestamp = NowEpochMs();
        prompt.sender_username = "Server";
        prompt.target_username = "";
        prompt.content = "ENTER_USERNAME";
        NetworkLayer::SendMessage(client_socket, prompt);

        reply = NetworkLayer::ReceiveMessage(client_socket);
        if (!reply.has_value()) {
            return std::nullopt;
        }
        username = reply->content;
        is_unique = UserManager::CheckUniqueness(username);

        if (is_unique == true) {
            user = User{};
            user.id = GetSocketId(client_socket);
            user.username = username;
            user.connected = true;
            user.joined_at = NowEpochMs();
            UserManager::AddUser(user, client_socket);

            prompt = Message{};
            prompt.type = MessageType::COMMAND_RESPONSE;
            prompt.timestamp = NowEpochMs();
            prompt.sender_username = "Server";
            prompt.target_username = "";
            prompt.content = "USERNAME_ACCEPTED";
            NetworkLayer::SendMessage(client_socket, prompt);
            return user;
        } else {
            prompt = Message{};
            prompt.type = MessageType::COMMAND_RESPONSE;
            prompt.timestamp = NowEpochMs();
            prompt.sender_username = "Server";
            prompt.target_username = "";
            prompt.content = "USERNAME_TAKEN";
            NetworkLayer::SendMessage(client_socket, prompt);
        }
        retries = retries + 1;
    }

    prompt = Message{};
    prompt.type = MessageType::COMMAND_RESPONSE;
    prompt.timestamp = NowEpochMs();
    prompt.sender_username = "Server";
    prompt.target_username = "";
    prompt.content = "AUTH_FAILED";
    NetworkLayer::SendMessage(client_socket, prompt);
    return std::nullopt;
}

void AddUser(const User& user, Socket client_socket) {
    std::lock_guard<std::mutex> lock(InternalMapMutex);
    std::pair<User, Socket> pair = std::make_pair(user, client_socket);
    InternalMap[user.username] = pair;
}

void RemoveUser(const std::string& username) {
    std::lock_guard<std::mutex> lock(InternalMapMutex);
    InternalMap.erase(username);
}

bool CheckUniqueness(const std::string& username) {
    std::lock_guard<std::mutex> lock(InternalMapMutex);
    if (InternalMap.find(username) != InternalMap.end()) {
        return false;
    } else {
        return true;
    }
}

Socket GetSocket(const std::string& username) {
    std::lock_guard<std::mutex> lock(InternalMapMutex);
    auto it = InternalMap.find(username);
    if (it != InternalMap.end()) {
        return it->second.second;
    } else {
        return -1;
    }
}

std::vector<std::string> GetAllUsernames() {
    std::lock_guard<std::mutex> lock(InternalMapMutex);
    std::vector<std::string> names;
    names.reserve(InternalMap.size());
    for (const auto& kv : InternalMap) {
        names.push_back(kv.first);
    }
    return names;
}

void ForEachUserSocket(const std::function<void(Socket)>& callback) {
    std::vector<Socket> sockets;
    {
        std::lock_guard<std::mutex> lock(InternalMapMutex);
        sockets.reserve(InternalMap.size());
        for (const auto& kv : InternalMap) {
            sockets.push_back(kv.second.second);
        }
    }
    for (Socket s : sockets) {
        callback(s);
    }
}

}
namespace CommandProcessor {

std::string Process(const Message& msg, Socket client_socket) {
    std::vector<std::string> names;
    std::string content;
    Message resp{};
    Message ack{};
    Message err{};

    if (msg.type == MessageType::USER_LIST_REQUEST) {
        names = UserManager::GetAllUsernames();
        {
            std::ostringstream oss;
            for (size_t i = 0; i < names.size(); ++i) {
                if (i > 0) oss << ",";
                oss << names[i];
            }
            content = oss.str();
        }
        resp = Message{};
        resp.type = MessageType::USER_LIST_RESPONSE;
        resp.timestamp = NowEpochMs();
        resp.sender_username = "Server";
        resp.target_username = "";
        resp.content = content;
        NetworkLayer::SendMessage(client_socket, resp);
        LoggingService::LogFromMessage(resp);
        return std::string("CONTINUE");
    } else if (msg.type == MessageType::PRIVATE_MESSAGE) {
        MessageRouter::SendPrivate(msg);
        LoggingService::LogFromMessage(msg);
        return std::string("CONTINUE");
    } else if (msg.type == MessageType::PUBLIC_MESSAGE) {
        MessageRouter::BroadcastPublic(msg);
        LoggingService::LogFromMessage(msg);
        return std::string("CONTINUE");
    } else if (msg.type == MessageType::COMMAND_RESPONSE && msg.content == "BYE") {
        ack = Message{};
        ack.type = MessageType::COMMAND_RESPONSE;
        ack.timestamp = NowEpochMs();
        ack.sender_username = "Server";
        ack.target_username = "";
        ack.content = "GOODBYE";
        NetworkLayer::SendMessage(client_socket, ack);
        return std::string("DISCONNECT");
    } else {
        err = Message{};
        err.type = MessageType::COMMAND_RESPONSE;
        err.timestamp = NowEpochMs();
        err.sender_username = "Server";
        err.target_username = "";
        err.content = "UNKNOWN_COMMAND";
        NetworkLayer::SendMessage(client_socket, err);
        return std::string("CONTINUE");
    }
}

}
namespace MessageRouter {

void BroadcastPublic(const Message& msg) {
    std::vector<Socket> sockets = MessageRouter::CollectAllSockets();
    size_t i = 0;
    while (i < sockets.size()) {
        Socket s = sockets[i];
        NetworkLayer::SendMessage(s, msg);
        i = i + 1;
    }
}

void SendPrivate(const Message& msg) {
    Socket target_socket = UserManager::GetSocket(msg.target_username);
    if (target_socket != -1) {
        NetworkLayer::SendMessage(target_socket, msg);
    } else {
        Message notify{};
        notify.type = MessageType::COMMAND_RESPONSE;
        notify.timestamp = NowEpochMs();
        notify.sender_username = "Server";
        notify.target_username = "";
        notify.content = std::string("USER_NOT_FOUND:") + msg.target_username;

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
    Message msg{};
    msg.type = MessageType::SYSTEM_ANNOUNCEMENT;
    msg.timestamp = NowEpochMs();
    msg.sender_username = "Server";
    msg.target_username = "";
    msg.content = text;
    MessageRouter::BroadcastPublic(msg);
    LoggingService::LogFromMessage(msg);
}

}
namespace {
    static std::string current_log_file = "chat_history.log";
}

namespace LoggingService {

void Initialize(const std::string& log_file_name) {
    current_log_file = log_file_name;
    File::OpenAppend(current_log_file);
}

void LogFromMessage(const Message& msg) {
    LogEntry entry{};
    entry.timestamp = msg.timestamp;
    entry.event_type = msg.type;
    entry.actor = msg.sender_username;
    entry.target = msg.target_username;
    entry.content = msg.content;
    LoggingService::Write(entry);
}

void LogSystem(const std::string& text) {
    LogEntry entry{};
    entry.timestamp = NowEpochMs();
    entry.event_type = MessageType::SYSTEM_ANNOUNCEMENT;
    entry.actor = "Server";
    entry.target = "";
    entry.content = text;
    LoggingService::Write(entry);
}

void Write(const LogEntry& entry) {
    std::ostringstream oss;
    oss << entry.timestamp << ","
        << static_cast<int>(entry.event_type) << ","
        << entry.actor << ","
        << entry.target << ","
        << entry.content;
    std::string line = oss.str();
    File::AppendLine(current_log_file, line);
}

}
namespace ClientHandler {

void ServeClient(Socket client_socket) {
    std::optional<User> user_opt = UserManager::Authenticate(client_socket);
    if (!user_opt.has_value()) {
        NetworkLayer::Close(client_socket);
        return;
    }
    User user = *user_opt;

    Message joinMsg{};
    joinMsg.type = MessageType::USER_JOINED;
    joinMsg.timestamp = NowEpochMs();
    joinMsg.sender_username = user.username;
    joinMsg.target_username = "";
    joinMsg.content = user.username + std::string(" joined");
    MessageRouter::BroadcastPublic(joinMsg);
    LoggingService::LogFromMessage(joinMsg);

    while (user.connected == true) {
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

    Message leaveMsg{};
    leaveMsg.type = MessageType::USER_LEFT;
    leaveMsg.timestamp = NowEpochMs();
    leaveMsg.sender_username = user.username;
    leaveMsg.target_username = "";
    leaveMsg.content = user.username + std::string(" left");
    MessageRouter::BroadcastPublic(leaveMsg);
    LoggingService::LogFromMessage(leaveMsg);
    NetworkLayer::Close(client_socket);
}

}
namespace {
    struct ThreadArg {
        void (*func)(Socket);
        Socket sock;
    };
    static void* ThreadTrampoline(void* p) {
        ThreadArg* a = static_cast<ThreadArg*>(p);
        auto f = a->func;
        Socket s = a->sock;
        delete a;
        f(s);
        return nullptr;
    }
    static void SpawnThread(void (*func)(Socket), Socket arg) {
        pthread_t tid;
        ThreadArg* ta = new ThreadArg{func, arg};
        pthread_create(&tid, nullptr, ThreadTrampoline, ta);
        pthread_detach(tid);
    }
}

namespace ConnectionManager {

void Run(Socket server_socket) {
    Socket client_socket;
    while (true) {
        try {
            client_socket = NetworkLayer::Accept(server_socket);
        } catch (...) {
            LoggingService::LogSystem("Accept failed");
            continue;
        }
        if (client_socket != -1) {
            SpawnThread(ClientHandler::ServeClient, client_socket);
        } else {
            LoggingService::LogSystem("Accept failed");
        }
    }
}

void ShutdownAll() {
    AnnouncementService::Broadcast("Server is shutting down");
    UserManager::ForEachUserSocket(NetworkLayer::Close);
    LoggingService::LogSystem("Server shutdown broadcasted");
}

}
void GracefulShutdown() {
    ConnectionManager::ShutdownAll();
    if (g_server_socket != -1) {
        NetworkLayer::Close(g_server_socket);
        g_server_socket = -1;
    }
    std::exit(0);
}

extern "C" void GracefulShutdownHandler(int signo) {
    (void)signo;
    GracefulShutdown();
}
#include <iostream>
#include <string>
#include <pthread.h>
#include <csignal>
#include <optional>
#include <cstdlib>
#include "common.h"
#include "network.h"
#include "console.h"

namespace {
    struct ThreadArg {
        void (*func)(Socket);
        Socket sock;
    };
    static void* ThreadTrampoline(void* p) {
        ThreadArg* a = static_cast<ThreadArg*>(p);
        auto f = a->func;
        Socket s = a->sock;
        delete a;
        f(s);
        return nullptr;
    }
    static void SpawnThread(void (*func)(Socket), Socket arg) {
        pthread_t tid;
        ThreadArg* ta = new ThreadArg{func, arg};
        pthread_create(&tid, nullptr, ThreadTrampoline, ta);
        pthread_detach(tid);
    }

    static bool StartsWith(const std::string& s, const std::string& prefix) {
        return s.size() >= prefix.size() && s.compare(0, prefix.size(), prefix) == 0;
    }
    static std::string ParseBetween(const std::string& s, const std::string& startToken, const std::string& endToken) {
        size_t start = s.find(startToken);
        if (start == std::string::npos) return "";
        start += startToken.size();
        size_t end;
        if (endToken.size() == 1) {
            end = s.find(endToken[0], start);
        } else {
            end = s.find(endToken, start);
        }
        if (end == std::string::npos) {
            return s.substr(start);
        }
        return s.substr(start, end - start);
    }
    static std::string RemainderAfterFirstSpace(const std::string& s) {
        size_t pos = s.find(' ');
        if (pos == std::string::npos) return "";
        return s.substr(pos + 1);
    }
}

namespace ClientCLI {

void RunClient(const std::string& server_host, int server_port) {
    Socket socket;
    std::optional<Message> prompt;
    std::string username;

    socket = NetworkLayer::Connect(server_host, server_port);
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
    SpawnThread(ClientCLI::ReceiveLoop, socket);
    ClientCLI::InputLoop(socket);
}

void ReceiveLoop(Socket socket) {
    while (true) {
        std::optional<Message> msgOpt = NetworkLayer::ReceiveMessage(socket);
        if (!msgOpt.has_value()) {
            Console::Print("Disconnected from server.");
            return;
        }
        const Message& msg = *msgOpt;
        if (msg.type == MessageType::COMMAND_RESPONSE && msg.content == "GOODBYE") {
            return;
        } else {
            if (msg.type == MessageType::USER_LIST_RESPONSE) {
                Console::Print(std::string("Online: ") + msg.content);
            } else if (msg.type == MessageType::SYSTEM_ANNOUNCEMENT) {
                Console::Print(std::string("[SERVER] ") + msg.content);
            } else if (msg.type == MessageType::PRIVATE_MESSAGE) {
                Console::Print(std::string("[PM from ") + msg.sender_username + "] " + msg.content);
            } else if (msg.type == MessageType::PUBLIC_MESSAGE) {
                Console::Print(msg.sender_username + std::string(": ") + msg.content);
            } else {
                Console::Print(std::string("[Info] ") + msg.content);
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
        } else if (StartsWith(line, "@") == true) {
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
