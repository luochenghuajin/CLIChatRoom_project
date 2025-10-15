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

    auto write_int32 = [&](int32_t v) {
        uint32_t netv = htonl(static_cast<uint32_t>(v));
        char bytes[4];
        std::memcpy(bytes, &netv, 4);
        buffer.insert(buffer.end(), bytes, bytes + 4);
    };

    auto write_int64 = [&](long long v) {
        uint64_t uv = static_cast<uint64_t>(v);
        for (int i = 7; i >= 0; --i) {
            unsigned char byte = static_cast<unsigned char>((uv >> (i * 8)) & 0xFFu);
            buffer.push_back(static_cast<char>(byte));
        }
    };

    auto write_string = [&](const std::string& s) {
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
}
namespace NetworkLayer {
Message Deserialize(const std::vector<char> &data) {
    size_t pos = 0;

    auto read_int32 = [&](int32_t &out) {
        if (pos + 4 > data.size()) {
            throw std::runtime_error("Deserialize: truncated int32");
        }
        uint32_t netv = 0;
        std::memcpy(&netv, &data[pos], 4);
        pos += 4;
        out = static_cast<int32_t>(ntohl(netv));
    };

    auto read_int64 = [&](long long &out) {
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

    auto read_string = [&](std::string &out) {
        int32_t len = 0;
        read_int32(len);
        if (len < 0 || pos + static_cast<size_t>(len) > data.size()) {
            throw std::runtime_error("Deserialize: invalid string length");
        }
        out.assign(data.data() + pos, static_cast<size_t>(len));
        pos += static_cast<size_t>(len);
    };

    Message msg;
    int32_t type_i32 = 0;
    read_int32(type_i32);
    msg.type = static_cast<MessageType>(type_i32);
    read_int64(msg.timestamp);
    read_string(msg.sender_username);
    read_string(msg.target_username);
    read_string(msg.content);
    return msg;
}
}
namespace NetworkLayer {
Socket StartServer(int listen_port) {
    Socket server_socket = ::socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket < 0) {
        throw std::runtime_error("StartServer: failed to open TCP socket");
    }

    int opt = 1;
    ::setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
#ifdef SO_REUSEPORT
    ::setsockopt(server_socket, SOL_SOCKET, SO_REUSEPORT, &opt, sizeof(opt));
#endif

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(static_cast<uint16_t>(listen_port));

    if (::bind(server_socket, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        ::close(server_socket);
        throw std::runtime_error("StartServer: bind failed");
    }

    if (::listen(server_socket, SOMAXCONN) < 0) {
        ::close(server_socket);
        throw std::runtime_error("StartServer: listen failed");
    }

    return server_socket;
}
}
namespace NetworkLayer {
Socket Accept(Socket server_socket) {
    sockaddr_in addr{};
    socklen_t addrlen = sizeof(addr);
    Socket client_socket = ::accept(server_socket, reinterpret_cast<sockaddr*>(&addr), &addrlen);
    if (client_socket < 0) {
        throw std::runtime_error("Accept: failed to accept connection");
    }
    return client_socket;
}
}
namespace NetworkLayer {
Socket Connect(const std::string &server_host, int server_port) {
    Socket client_socket = ::socket(AF_INET, SOCK_STREAM, 0);
    if (client_socket < 0) {
        throw std::runtime_error("Connect: failed to open TCP socket");
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(static_cast<uint16_t>(server_port));
    if (::inet_pton(AF_INET, server_host.c_str(), &addr.sin_addr) != 1) {
        ::close(client_socket);
        throw std::runtime_error("Connect: invalid server host");
    }

    if (::connect(client_socket, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        ::close(client_socket);
        throw std::runtime_error("Connect: connection failed");
    }

    return client_socket;
}
}
namespace NetworkLayer {
bool SendMessage(Socket sock, const Message &message) {
    std::vector<char> serialized = Serialize(message);
    size_t total_sent = 0;
    while (total_sent < serialized.size()) {
        ssize_t n = ::send(sock, serialized.data() + total_sent, serialized.size() - total_sent, 0);
        if (n <= 0) {
            return false;
        }
        total_sent += static_cast<size_t>(n);
    }
    return true;
}
}
namespace NetworkLayer {
std::optional<Message> ReceiveMessage(Socket sock) {
    std::vector<char> serialized(8192);
    ssize_t n = ::recv(sock, serialized.data(), serialized.size(), 0);
    if (n <= 0) {
        return std::nullopt;
    }
    serialized.resize(static_cast<size_t>(n));
    Message msg = Deserialize(serialized);
    return msg;
}
}
namespace NetworkLayer {
void Close(Socket sock) {
    ::close(sock);
}
}
#include "services.h"
#include <sstream>
#include <algorithm>

namespace {
std::unordered_map<std::string, std::pair<User, Socket>> InternalMap;
}

namespace UserManager {
std::optional<User> Authenticate(Socket client_socket) {
    int retries = 0;
    const int N = 3;
    while (retries < N) {
        Message prompt;
        prompt.type = MessageType::COMMAND_RESPONSE;
        prompt.timestamp = NowEpochMs();
        prompt.sender_username = "Server";
        prompt.target_username = "";
        prompt.content = "ENTER_USERNAME";
        NetworkLayer::SendMessage(client_socket, prompt);

        auto reply = NetworkLayer::ReceiveMessage(client_socket);
        if (!reply) {
            return std::nullopt;
        }

        std::string username = reply->content;
        bool is_unique = UserManager::CheckUniqueness(username);
        if (is_unique == true) {
            User user;
            user.id = client_socket;
            user.username = username;
            user.connected = true;
            user.joined_at = NowEpochMs();
            UserManager::AddUser(user, client_socket);

            Message accepted;
            accepted.type = MessageType::COMMAND_RESPONSE;
            accepted.timestamp = NowEpochMs();
            accepted.sender_username = "Server";
            accepted.target_username = "";
            accepted.content = "USERNAME_ACCEPTED";
            NetworkLayer::SendMessage(client_socket, accepted);
            return user;
        } else {
            Message taken;
            taken.type = MessageType::COMMAND_RESPONSE;
            taken.timestamp = NowEpochMs();
            taken.sender_username = "Server";
            taken.target_username = "";
            taken.content = "USERNAME_TAKEN";
            NetworkLayer::SendMessage(client_socket, taken);
        }
        retries = retries + 1;
    }
    Message failed;
    failed.type = MessageType::COMMAND_RESPONSE;
    failed.timestamp = NowEpochMs();
    failed.sender_username = "Server";
    failed.target_username = "";
    failed.content = "AUTH_FAILED";
    NetworkLayer::SendMessage(client_socket, failed);
    return std::nullopt;
}
}
namespace UserManager {
void AddUser(const User& user, Socket client_socket) {
    std::pair<User, Socket> pair = std::make_pair(user, client_socket);
    InternalMap[user.username] = pair;
}
}
namespace UserManager {
void RemoveUser(const std::string& username) {
    InternalMap.erase(username);
}
}
namespace UserManager {
bool CheckUniqueness(const std::string& username) {
    return InternalMap.find(username) == InternalMap.end();
}
}
namespace UserManager {
Socket GetSocket(const std::string& username) {
    auto it = InternalMap.find(username);
    if (it != InternalMap.end()) {
        return it->second.second;
    } else {
        return -1;
    }
}
}
namespace UserManager {
std::vector<std::string> GetAllUsernames() {
    std::vector<std::string> names;
    names.reserve(InternalMap.size());
    for (const auto& kv : InternalMap) {
        names.push_back(kv.first);
    }
    return names;
}
}
namespace UserManager {
void ForEachUserSocket(const std::function<void(Socket)>& callback) {
    std::vector<std::pair<User, Socket>> values;
    values.reserve(InternalMap.size());
    for (const auto& kv : InternalMap) {
        values.push_back(kv.second);
    }
    for (size_t i = 0; i < values.size(); ++i) {
        const auto& pair = values[i];
        callback(pair.second);
    }
}
}
namespace CommandProcessor {
std::string Process(const Message& msg, Socket client_socket) {
    if (msg.type == MessageType::USER_LIST_REQUEST) {
        std::vector<std::string> names = UserManager::GetAllUsernames();
        std::ostringstream oss;
        for (size_t i = 0; i < names.size(); ++i) {
            if (i > 0) oss << ",";
            oss << names[i];
        }
        std::string content = oss.str();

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
namespace MessageRouter {
void BroadcastPublic(const Message& msg) {
    std::vector<Socket> sockets = MessageRouter::CollectAllSockets();
    size_t i = 0;
    while (i < sockets.size()) {
        Socket s = sockets[i];
        NetworkLayer::SendMessage(s, msg);
        ++i;
    }
}
}
namespace MessageRouter {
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
}
namespace MessageRouter {
std::vector<Socket> CollectAllSockets() {
    std::vector<Socket> sockets;
    UserManager::ForEachUserSocket([&](Socket s) {
        sockets.push_back(s);
    });
    return sockets;
}
}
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
namespace {
std::string current_log_file = "chat_history.log";
}

namespace LoggingService {
void Initialize(const std::string& log_file_name) {
    current_log_file = log_file_name;
    File::OpenAppend(current_log_file);
}
}
namespace LoggingService {
void LogFromMessage(const Message& msg) {
    LogEntry entry;
    entry.timestamp = msg.timestamp;
    entry.event_type = msg.type;
    entry.actor = msg.sender_username;
    entry.target = msg.target_username;
    entry.content = msg.content;
    LoggingService::Write(entry);
}
}
namespace LoggingService {
void LogSystem(const std::string& text) {
    LogEntry entry;
    entry.timestamp = NowEpochMs();
    entry.event_type = MessageType::SYSTEM_ANNOUNCEMENT;
    entry.actor = "Server";
    entry.target = "";
    entry.content = text;
    LoggingService::Write(entry);
}
}
namespace LoggingService {
void Write(const LogEntry& entry) {
    std::ostringstream oss;
    oss << entry.timestamp << ","
        << static_cast<int>(entry.event_type) << ","
        << entry.actor << ","
        << entry.target << ","
        << entry.content;
    File::AppendLine(current_log_file, oss.str());
}
}
namespace ClientHandler {
void ServeClient(Socket client_socket) {
    std::optional<User> user_opt = UserManager::Authenticate(client_socket);
    if (!user_opt) {
        NetworkLayer::Close(client_socket);
        return;
    }
    User user = *user_opt;

    Message joinMsg;
    joinMsg.type = MessageType::USER_JOINED;
    joinMsg.timestamp = NowEpochMs();
    joinMsg.sender_username = user.username;
    joinMsg.target_username = "";
    joinMsg.content = user.username + std::string(" joined");
    MessageRouter::BroadcastPublic(joinMsg);
    LoggingService::LogFromMessage(joinMsg);

    while (user.connected == true) {
        auto incoming_opt = NetworkLayer::ReceiveMessage(client_socket);
        if (!incoming_opt) {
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
    Message leaveMsg;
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
void* ClientThreadMain(void* arg) {
    Socket sock = *static_cast<Socket*>(arg);
    delete static_cast<Socket*>(arg);
    ClientHandler::ServeClient(sock);
    return nullptr;
}
}

namespace ConnectionManager {
void Run(Socket server_socket) {
    while (true) {
        try {
            Socket client_socket = NetworkLayer::Accept(server_socket);
            if (client_socket >= 0) {
                pthread_t tid;
                Socket* arg = new Socket(client_socket);
                if (pthread_create(&tid, nullptr, ClientThreadMain, arg) == 0) {
                    pthread_detach(tid);
                } else {
                    delete arg;
                    NetworkLayer::Close(client_socket);
                    LoggingService::LogSystem("Thread spawn failed");
                }
            } else {
                LoggingService::LogSystem("Accept failed");
            }
        } catch (const std::exception&) {
            LoggingService::LogSystem("Accept failed");
        }
    }
}
}
namespace ConnectionManager {
void ShutdownAll() {
    AnnouncementService::Broadcast("Server is shutting down");
    UserManager::ForEachUserSocket([](Socket s) {
        NetworkLayer::Close(s);
    });
    LoggingService::LogSystem("Server shutdown broadcasted");
}
}
Socket server_socket;
extern "C" void GracefulShutdownHandler(int signo) {
    (void)signo;
    ConnectionManager::ShutdownAll();
    if (g_server_socket != -1) {
        NetworkLayer::Close(g_server_socket);
        g_server_socket = -1;
    }
    std::exit(0);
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

namespace ClientCLI {
void ReceiveLoop(Socket socket);
void InputLoop(Socket socket);
}

namespace {
void* ClientReceiveThreadMain(void* arg) {
    Socket sock = *static_cast<Socket*>(arg);
    delete static_cast<Socket*>(arg);
    ClientCLI::ReceiveLoop(sock);
    return nullptr;
}
}

namespace ClientCLI {
void RunClient(const std::string& server_host, int server_port) {
    Socket socket = NetworkLayer::Connect(server_host, server_port);
    while (true) {
        auto prompt = NetworkLayer::ReceiveMessage(socket);
        if (!prompt) {
            Console::Print("Connection closed during authentication.");
            NetworkLayer::Close(socket);
            return;
        }
        if (prompt->content == "ENTER_USERNAME") {
            Console::Print("Please enter your username:");
            std::string username = Console::ReadLine();
            Message m;
            m.type = MessageType::COMMAND_RESPONSE;
            m.timestamp = NowEpochMs();
            m.sender_username = "";
            m.target_username = "";
            m.content = username;
            NetworkLayer::SendMessage(socket, m);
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
    pthread_t tid;
    Socket* arg = new Socket(socket);
    if (pthread_create(&tid, nullptr, ClientReceiveThreadMain, arg) == 0) {
        pthread_detach(tid);
    } else {
        delete arg;
    }
    ClientCLI::InputLoop(socket);
}
}
namespace ClientCLI {
void ReceiveLoop(Socket socket) {
    while (true) {
        auto msgOpt = NetworkLayer::ReceiveMessage(socket);
        if (!msgOpt) {
            Console::Print("Disconnected from server.");
            return;
        }
        const Message& msg = *msgOpt;
        if (msg.type == MessageType::COMMAND_RESPONSE && msg.content == "GOODBYE") {
            return;
        } else {
            if (msg.type == MessageType::USER_LIST_RESPONSE) {
                Console::Print("Online: " + msg.content);
            } else if (msg.type == MessageType::SYSTEM_ANNOUNCEMENT) {
                Console::Print("[SERVER] " + msg.content);
            } else if (msg.type == MessageType::PRIVATE_MESSAGE) {
                Console::Print("[PM from " + msg.sender_username + "] " + msg.content);
            } else if (msg.type == MessageType::PUBLIC_MESSAGE) {
                Console::Print(msg.sender_username + ": " + msg.content);
            } else {
                Console::Print("[Info] " + msg.content);
            }
        }
    }
}
}
namespace ClientCLI {
void InputLoop(Socket socket) {
    while (true) {
        std::string line = Console::ReadLine();
        if (line.empty()) {
            continue;
        }
        if (line == "/bye") {
            Message m;
            m.type = MessageType::COMMAND_RESPONSE;
            m.timestamp = NowEpochMs();
            m.sender_username = "";
            m.target_username = "";
            m.content = "BYE";
            NetworkLayer::SendMessage(socket, m);
            NetworkLayer::Close(socket);
            return;
        } else if (line == "/list") {
            Message m;
            m.type = MessageType::USER_LIST_REQUEST;
            m.timestamp = NowEpochMs();
            m.sender_username = "";
            m.target_username = "";
            m.content = "";
            NetworkLayer::SendMessage(socket, m);
        } else if (!line.empty() && line[0] == '@') {
            std::string target;
            std::string body;
            size_t space_pos = line.find(' ');
            if (space_pos == std::string::npos) {
                target = line.substr(1);
                body = "";
            } else {
                target = line.substr(1, space_pos - 1);
                body = line.substr(space_pos + 1);
            }
            Message m;
            m.type = MessageType::PRIVATE_MESSAGE;
            m.timestamp = NowEpochMs();
            m.sender_username = "";
            m.target_username = target;
            m.content = body;
            NetworkLayer::SendMessage(socket, m);
        } else {
            Message m;
            m.type = MessageType::PUBLIC_MESSAGE;
            m.timestamp = NowEpochMs();
            m.sender_username = "";
            m.target_username = "";
            m.content = line;
            NetworkLayer::SendMessage(socket, m);
        }
    }
}
}
