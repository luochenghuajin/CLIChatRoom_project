@@ FILE: CLICHATROOM/network.cpp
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

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg);
}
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

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg);
}

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg) {
    std::vector<char> buffer;
}
}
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

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg);
}

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg) {
    std::vector<char> buffer;
    buffer.clear();
}
}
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

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg);
}

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg) {
    std::vector<char> buffer;
    buffer.clear();
    void write_int32(int32_t v);
}
}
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

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg) {
    std::vector<char> buffer;
    buffer.clear();
    auto write_int32 = [&](int32_t v) {
        int32_t netv;
    };
}
}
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

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg) {
    std::vector<char> buffer;
    buffer.clear();
    auto write_int32 = [&](int32_t v) {
        int32_t netv;
        netv = static_cast<int32_t>(htonl(static_cast<uint32_t>(v)));
    };
}
}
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

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg) {
    std::vector<char> buffer;
    buffer.clear();
    auto write_int32 = [&](int32_t v) {
        int32_t netv;
        netv = static_cast<int32_t>(htonl(static_cast<uint32_t>(v)));
        std::vector<char> bytes;
    };
}
}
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

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg);
}

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg) {
    std::vector<char> buffer;
    buffer.clear();
    auto write_int32 = [&](int32_t v) {
        int32_t netv;
        netv = static_cast<int32_t>(htonl(static_cast<uint32_t>(v)));
        std::vector<char> bytes;
        bytes.resize(sizeof(int32_t));
        std::memcpy(bytes.data(), &netv, sizeof(netv));
    };
}
}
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

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg);
}

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg) {
    std::vector<char> buffer;
    buffer.clear();
    auto write_int32 = [&](int32_t v) {
        int32_t netv;
        netv = static_cast<int32_t>(htonl(static_cast<uint32_t>(v)));
        std::vector<char> bytes;
        bytes.resize(sizeof(int32_t));
        std::memcpy(bytes.data(), &netv, sizeof(netv));
        buffer.insert(buffer.end(), bytes.begin(), bytes.end());
    };
}
}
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

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg);
}

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg) {
    std::vector<char> buffer;
    buffer.clear();
    auto write_int32 = [&](int32_t v) {
        int32_t netv;
        netv = static_cast<int32_t>(htonl(static_cast<uint32_t>(v)));
        std::vector<char> bytes;
        bytes.resize(sizeof(int32_t));
        std::memcpy(bytes.data(), &netv, sizeof(netv));
        buffer.insert(buffer.end(), bytes.begin(), bytes.end());
    };
}
}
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

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg) {
    std::vector<char> buffer;
    buffer.clear();
    auto write_int32 = [&](int32_t v) {
        int32_t netv;
        netv = static_cast<int32_t>(htonl(static_cast<uint32_t>(v)));
        std::vector<char> bytes;
        bytes.resize(sizeof(int32_t));
        std::memcpy(bytes.data(), &netv, sizeof(netv));
        buffer.insert(buffer.end(), bytes.begin(), bytes.end());
    };
    auto write_int64 = [&](int64_t v) {
    };
}
}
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

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg);
}

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg) {
    std::vector<char> buffer;
    buffer.clear();
    auto write_int32 = [&](int32_t v) {
        int32_t netv;
        netv = static_cast<int32_t>(htonl(static_cast<uint32_t>(v)));
        std::vector<char> bytes;
        bytes.resize(sizeof(int32_t));
        std::memcpy(bytes.data(), &netv, sizeof(netv));
        buffer.insert(buffer.end(), bytes.begin(), bytes.end());
    };
    auto write_int64 = [&](int64_t v) {
        uint64_t uv;
    };
}
}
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

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg);
}

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg) {
    std::vector<char> buffer;
    buffer.clear();
    auto write_int32 = [&](int32_t v) {
        int32_t netv;
        netv = static_cast<int32_t>(htonl(static_cast<uint32_t>(v)));
        std::vector<char> bytes;
        bytes.resize(sizeof(int32_t));
        std::memcpy(bytes.data(), &netv, sizeof(netv));
        buffer.insert(buffer.end(), bytes.begin(), bytes.end());
    };
    auto write_int64 = [&](int64_t v) {
        uint64_t uv;
        uv = static_cast<uint64_t>(v);
    };
}
}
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

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg);
}

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg) {
    std::vector<char> buffer;
    buffer.clear();
    auto write_int32 = [&](int32_t v) {
        int32_t netv;
        netv = static_cast<int32_t>(htonl(static_cast<uint32_t>(v)));
        std::vector<char> bytes;
        bytes.resize(sizeof(int32_t));
        std::memcpy(bytes.data(), &netv, sizeof(netv));
        buffer.insert(buffer.end(), bytes.begin(), bytes.end());
    };
    auto write_int64 = [&](int64_t v) {
        uint64_t uv;
        uv = static_cast<uint64_t>(v);
        for (int i = 7; i >= 0; --i) {
        }
    };
}
}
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

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg);
}

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg) {
    std::vector<char> buffer;
    buffer.clear();
    auto write_int32 = [&](int32_t v) {
        int32_t netv;
        netv = static_cast<int32_t>(htonl(static_cast<uint32_t>(v)));
        std::vector<char> bytes;
        bytes.resize(sizeof(int32_t));
        std::memcpy(bytes.data(), &netv, sizeof(netv));
        buffer.insert(buffer.end(), bytes.begin(), bytes.end());
    };
    auto write_int64 = [&](int64_t v) {
        uint64_t uv;
        uv = static_cast<uint64_t>(v);
        for (int i = 7; i >= 0; --i) {
            unsigned char byte;
        }
    };
}
}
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

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg);
}

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg) {
    std::vector<char> buffer;
    buffer.clear();
    auto write_int32 = [&](int32_t v) {
        int32_t netv;
        netv = static_cast<int32_t>(htonl(static_cast<uint32_t>(v)));
        std::vector<char> bytes;
        bytes.resize(sizeof(int32_t));
        std::memcpy(bytes.data(), &netv, sizeof(netv));
        buffer.insert(buffer.end(), bytes.begin(), bytes.end());
    };
    auto write_int64 = [&](int64_t v) {
        uint64_t uv;
        uv = static_cast<uint64_t>(v);
        for (int i = 7; i >= 0; --i) {
            unsigned char byte;
            byte = static_cast<unsigned char>((uv >> (i * 8)) & 0xFFu);
        }
    };
}
}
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

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg);
}

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg) {
    std::vector<char> buffer;
    buffer.clear();
    auto write_int32 = [&](int32_t v) {
        int32_t netv;
        netv = static_cast<int32_t>(htonl(static_cast<uint32_t>(v)));
        std::vector<char> bytes;
        bytes.resize(sizeof(int32_t));
        std::memcpy(bytes.data(), &netv, sizeof(netv));
        buffer.insert(buffer.end(), bytes.begin(), bytes.end());
    };
    auto write_int64 = [&](int64_t v) {
        uint64_t uv;
        uv = static_cast<uint64_t>(v);
        for (int i = 7; i >= 0; --i) {
            unsigned char byte;
            byte = static_cast<unsigned char>((uv >> (i * 8)) & 0xFFu);
            buffer.push_back(static_cast<char>(byte));
        }
    };
}
}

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

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg);
}

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg) {
    std::vector<char> buffer;
    buffer.clear();
    auto write_int32 = [&](int32_t v) {
        int32_t netv;
        netv = static_cast<int32_t>(htonl(static_cast<uint32_t>(v)));
        std::vector<char> bytes;
        bytes.resize(sizeof(int32_t));
        std::memcpy(bytes.data(), &netv, sizeof(netv));
        buffer.insert(buffer.end(), bytes.begin(), bytes.end());
    };
    auto write_int64 = [&](int64_t v) {
        uint64_t uv;
        uv = static_cast<uint64_t>(v);
        for (int i = 7; i >= 0; --i) {
            unsigned char byte;
            byte = static_cast<unsigned char>((uv >> (i * 8)) & 0xFFu);
            buffer.push_back(static_cast<char>(byte));
        }
    };
}
}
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

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg);
}

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg) {
    std::vector<char> buffer;
    buffer.clear();
    auto write_int32 = [&](int32_t v) {
        int32_t netv;
        netv = static_cast<int32_t>(htonl(static_cast<uint32_t>(v)));
        std::vector<char> bytes;
        bytes.resize(sizeof(int32_t));
        std::memcpy(bytes.data(), &netv, sizeof(netv));
        buffer.insert(buffer.end(), bytes.begin(), bytes.end());
    };
    auto write_int64 = [&](int64_t v) {
        uint64_t uv;
        uv = static_cast<uint64_t>(v);
        for (int i = 7; i >= 0; --i) {
            unsigned char byte;
            byte = static_cast<unsigned char>((uv >> (i * 8)) & 0xFFu);
            buffer.push_back(static_cast<char>(byte));
        }
    };
    auto write_string = [&](const std::string& s) {
    };
}
}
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

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg);
}

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg) {
    std::vector<char> buffer;
    buffer.clear();
    auto write_int32 = [&](int32_t v) {
        int32_t netv;
        netv = static_cast<int32_t>(htonl(static_cast<uint32_t>(v)));
        std::vector<char> bytes;
        bytes.resize(sizeof(int32_t));
        std::memcpy(bytes.data(), &netv, sizeof(netv));
        buffer.insert(buffer.end(), bytes.begin(), bytes.end());
    };
    auto write_int64 = [&](int64_t v) {
        uint64_t uv;
        uv = static_cast<uint64_t>(v);
        for (int i = 7; i >= 0; --i) {
            unsigned char byte;
            byte = static_cast<unsigned char>((uv >> (i * 8)) & 0xFFu);
            buffer.push_back(static_cast<char>(byte));
        }
    };
    auto write_string = [&](const std::string& s) {
        int32_t len;
    };
}
}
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

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg);
}

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg) {
    std::vector<char> buffer;
    buffer.clear();
    auto write_int32 = [&](int32_t v) {
        int32_t netv;
        netv = static_cast<int32_t>(htonl(static_cast<uint32_t>(v)));
        std::vector<char> bytes;
        bytes.resize(sizeof(int32_t));
        std::memcpy(bytes.data(), &netv, sizeof(netv));
        buffer.insert(buffer.end(), bytes.begin(), bytes.end());
    };
    auto write_int64 = [&](int64_t v) {
        uint64_t uv;
        uv = static_cast<uint64_t>(v);
        for (int i = 7; i >= 0; --i) {
            unsigned char byte;
            byte = static_cast<unsigned char>((uv >> (i * 8)) & 0xFFu);
            buffer.push_back(static_cast<char>(byte));
        }
    };
    auto write_string = [&](const std::string& s) {
        int32_t len;
        len = static_cast<int32_t>(s.size());
    };
}
}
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

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg);
}

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg) {
    std::vector<char> buffer;
    buffer.clear();
    auto write_int32 = [&](int32_t v) {
        int32_t netv;
        netv = static_cast<int32_t>(htonl(static_cast<uint32_t>(v)));
        std::vector<char> bytes;
        bytes.resize(sizeof(int32_t));
        std::memcpy(bytes.data(), &netv, sizeof(netv));
        buffer.insert(buffer.end(), bytes.begin(), bytes.end());
    };
    auto write_int64 = [&](int64_t v) {
        uint64_t uv;
        uv = static_cast<uint64_t>(v);
        for (int i = 7; i >= 0; --i) {
            unsigned char byte;
            byte = static_cast<unsigned char>((uv >> (i * 8)) & 0xFFu);
            buffer.push_back(static_cast<char>(byte));
        }
    };
    auto write_string = [&](const std::string& s) {
        int32_t len;
        len = static_cast<int32_t>(s.size());
        write_int32(len);
    };
}
}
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

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg);
}

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg) {
    std::vector<char> buffer;
    buffer.clear();
    auto write_int32 = [&](int32_t v) {
        int32_t netv;
        netv = static_cast<int32_t>(htonl(static_cast<uint32_t>(v)));
        std::vector<char> bytes;
        bytes.resize(sizeof(int32_t));
        std::memcpy(bytes.data(), &netv, sizeof(netv));
        buffer.insert(buffer.end(), bytes.begin(), bytes.end());
    };
    auto write_int64 = [&](int64_t v) {
        uint64_t uv;
        uv = static_cast<uint64_t>(v);
        for (int i = 7; i >= 0; --i) {
            unsigned char byte;
            byte = static_cast<unsigned char>((uv >> (i * 8)) & 0xFFu);
            buffer.push_back(static_cast<char>(byte));
        }
    };
    auto write_string = [&](const std::string& s) {
        int32_t len;
        len = static_cast<int32_t>(s.size());
        write_int32(len);
        buffer.insert(buffer.end(), s.begin(), s.end());
    };
}
}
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

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg);
}

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg) {
    std::vector<char> buffer;
    buffer.clear();
    auto write_int32 = [&](int32_t v) {
        int32_t netv;
        netv = static_cast<int32_t>(htonl(static_cast<uint32_t>(v)));
        std::vector<char> bytes;
        bytes.resize(sizeof(int32_t));
        std::memcpy(bytes.data(), &netv, sizeof(netv));
        buffer.insert(buffer.end(), bytes.begin(), bytes.end());
    };
    auto write_int64 = [&](int64_t v) {
        uint64_t uv;
        uv = static_cast<uint64_t>(v);
        for (int i = 7; i >= 0; --i) {
            unsigned char byte;
            byte = static_cast<unsigned char>((uv >> (i * 8)) & 0xFFu);
            buffer.push_back(static_cast<char>(byte));
        }
    };
    auto write_string = [&](const std::string& s) {
        int32_t len;
        len = static_cast<int32_t>(s.size());
        write_int32(len);
        buffer.insert(buffer.end(), s.begin(), s.end());
    };
}
}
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

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg);
}

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg) {
    std::vector<char> buffer;
    buffer.clear();
    auto write_int32 = [&](int32_t v) {
        int32_t netv;
        netv = static_cast<int32_t>(htonl(static_cast<uint32_t>(v)));
        std::vector<char> bytes;
        bytes.resize(sizeof(int32_t));
        std::memcpy(bytes.data(), &netv, sizeof(netv));
        buffer.insert(buffer.end(), bytes.begin(), bytes.end());
    };
    auto write_int64 = [&](int64_t v) {
        uint64_t uv;
        uv = static_cast<uint64_t>(v);
        for (int i = 7; i >= 0; --i) {
            unsigned char byte;
            byte = static_cast<unsigned char>((uv >> (i * 8)) & 0xFFu);
            buffer.push_back(static_cast<char>(byte));
        }
    };
    auto write_string = [&](const std::string& s) {
        int32_t len;
        len = static_cast<int32_t>(s.size());
        write_int32(len);
        buffer.insert(buffer.end(), s.begin(), s.end());
    };
    write_int32(static_cast<int32_t>(msg.type));
}
}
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

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg);
}

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg) {
    std::vector<char> buffer;
    buffer.clear();
    auto write_int32 = [&](int32_t v) {
        int32_t netv;
        netv = static_cast<int32_t>(htonl(static_cast<uint32_t>(v)));
        std::vector<char> bytes;
        bytes.resize(sizeof(int32_t));
        std::memcpy(bytes.data(), &netv, sizeof(netv));
        buffer.insert(buffer.end(), bytes.begin(), bytes.end());
    };
    auto write_int64 = [&](int64_t v) {
        uint64_t uv;
        uv = static_cast<uint64_t>(v);
        for (int i = 7; i >= 0; --i) {
            unsigned char byte;
            byte = static_cast<unsigned char>((uv >> (i * 8)) & 0xFFu);
            buffer.push_back(static_cast<char>(byte));
        }
    };
    auto write_string = [&](const std::string& s) {
        int32_t len;
        len = static_cast<int32_t>(s.size());
        write_int32(len);
        buffer.insert(buffer.end(), s.begin(), s.end());
    };
    write_int32(static_cast<int32_t>(msg.type));
    write_int64(msg.timestamp);
}
}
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

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg);
}

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg) {
    std::vector<char> buffer;
    buffer.clear();
    auto write_int32 = [&](int32_t v) {
        int32_t netv;
        netv = static_cast<int32_t>(htonl(static_cast<uint32_t>(v)));
        std::vector<char> bytes;
        bytes.resize(sizeof(int32_t));
        std::memcpy(bytes.data(), &netv, sizeof(netv));
        buffer.insert(buffer.end(), bytes.begin(), bytes.end());
    };
    auto write_int64 = [&](int64_t v) {
        uint64_t uv;
        uv = static_cast<uint64_t>(v);
        for (int i = 7; i >= 0; --i) {
            unsigned char byte;
            byte = static_cast<unsigned char>((uv >> (i * 8)) & 0xFFu);
            buffer.push_back(static_cast<char>(byte));
        }
    };
    auto write_string = [&](const std::string& s) {
        int32_t len;
        len = static_cast<int32_t>(s.size());
        write_int32(len);
        buffer.insert(buffer.end(), s.begin(), s.end());
    };
    write_int32(static_cast<int32_t>(msg.type));
    write_int64(msg.timestamp);
    write_string(msg.sender_username);
}
}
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

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg);
}

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg) {
    std::vector<char> buffer;
    buffer.clear();
    auto write_int32 = [&](int32_t v) {
        int32_t netv;
        netv = static_cast<int32_t>(htonl(static_cast<uint32_t>(v)));
        std::vector<char> bytes;
        bytes.resize(sizeof(int32_t));
        std::memcpy(bytes.data(), &netv, sizeof(netv));
        buffer.insert(buffer.end(), bytes.begin(), bytes.end());
    };
    auto write_int64 = [&](int64_t v) {
        uint64_t uv;
        uv = static_cast<uint64_t>(v);
        for (int i = 7; i >= 0; --i) {
            unsigned char byte;
            byte = static_cast<unsigned char>((uv >> (i * 8)) & 0xFFu);
            buffer.push_back(static_cast<char>(byte));
        }
    };
    auto write_string = [&](const std::string& s) {
        int32_t len;
        len = static_cast<int32_t>(s.size());
        write_int32(len);
        buffer.insert(buffer.end(), s.begin(), s.end());
    };
    write_int32(static_cast<int32_t>(msg.type));
    write_int64(msg.timestamp);
    write_string(msg.sender_username);
    write_string(msg.target_username);
}
}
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

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg);
}

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg) {
    std::vector<char> buffer;
    buffer.clear();
    auto write_int32 = [&](int32_t v) {
        int32_t netv;
        netv = static_cast<int32_t>(htonl(static_cast<uint32_t>(v)));
        std::vector<char> bytes;
        bytes.resize(sizeof(int32_t));
        std::memcpy(bytes.data(), &netv, sizeof(netv));
        buffer.insert(buffer.end(), bytes.begin(), bytes.end());
    };
    auto write_int64 = [&](int64_t v) {
        uint64_t uv;
        uv = static_cast<uint64_t>(v);
        for (int i = 7; i >= 0; --i) {
            unsigned char byte;
            byte = static_cast<unsigned char>((uv >> (i * 8)) & 0xFFu);
            buffer.push_back(static_cast<char>(byte));
        }
    };
    auto write_string = [&](const std::string& s) {
        int32_t len;
        len = static_cast<int32_t>(s.size());
        write_int32(len);
        buffer.insert(buffer.end(), s.begin(), s.end());
    };
    write_int32(static_cast<int32_t>(msg.type));
    write_int64(msg.timestamp);
    write_string(msg.sender_username);
    write_string(msg.target_username);
    write_string(msg.content);
}
}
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

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg);
}

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg) {
    std::vector<char> buffer;
    buffer.clear();
    auto write_int32 = [&](int32_t v) {
        int32_t netv;
        netv = static_cast<int32_t>(htonl(static_cast<uint32_t>(v)));
        std::vector<char> bytes;
        bytes.resize(sizeof(int32_t));
        std::memcpy(bytes.data(), &netv, sizeof(netv));
        buffer.insert(buffer.end(), bytes.begin(), bytes.end());
    };
    auto write_int64 = [&](int64_t v) {
        uint64_t uv;
        uv = static_cast<uint64_t>(v);
        for (int i = 7; i >= 0; --i) {
            unsigned char byte;
            byte = static_cast<unsigned char>((uv >> (i * 8)) & 0xFFu);
            buffer.push_back(static_cast<char>(byte));
        }
    };
    auto write_string = [&](const std::string& s) {
        int32_t len;
        len = static_cast<int32_t>(s.size());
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

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg);
}

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg) {
    std::vector<char> buffer;
    buffer.clear();
    auto write_int32 = [&](int32_t v) {
        int32_t netv;
        netv = static_cast<int32_t>(htonl(static_cast<uint32_t>(v)));
        std::vector<char> bytes;
        bytes.resize(sizeof(int32_t));
        std::memcpy(bytes.data(), &netv, sizeof(netv));
        buffer.insert(buffer.end(), bytes.begin(), bytes.end());
    };
    auto write_int64 = [&](int64_t v) {
        uint64_t uv;
        uv = static_cast<uint64_t>(v);
        for (int i = 7; i >= 0; --i) {
            unsigned char byte;
            byte = static_cast<unsigned char>((uv >> (i * 8)) & 0xFFu);
            buffer.push_back(static_cast<char>(byte));
        }
    };
    auto write_string = [&](const std::string& s) {
        int32_t len;
        len = static_cast<int32_t>(s.size());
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
}
}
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

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg);
}

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg) {
    std::vector<char> buffer;
    buffer.clear();
    auto write_int32 = [&](int32_t v) {
        int32_t netv;
        netv = static_cast<int32_t>(htonl(static_cast<uint32_t>(v)));
        std::vector<char> bytes;
        bytes.resize(sizeof(int32_t));
        std::memcpy(bytes.data(), &netv, sizeof(netv));
        buffer.insert(buffer.end(), bytes.begin(), bytes.end());
    };
    auto write_int64 = [&](int64_t v) {
        uint64_t uv;
        uv = static_cast<uint64_t>(v);
        for (int i = 7; i >= 0; --i) {
            unsigned char byte;
            byte = static_cast<unsigned char>((uv >> (i * 8)) & 0xFFu);
            buffer.push_back(static_cast<char>(byte));
        }
    };
    auto write_string = [&](const std::string& s) {
        int32_t len;
        len = static_cast<int32_t>(s.size());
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
    int pos;
}
}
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

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg);
}

namespace NetworkLayer {
std::vector<char> Serialize(const Message &msg) {
    std::vector<char> buffer;
    buffer.clear();
    auto write_int32 = [&](int32_t v) {
        int32_t netv;
        netv = static_cast<int32_t>(htonl(static_cast<uint32_t>(v)));
        std::vector<char> bytes;
        bytes.resize(sizeof(int32_t));
        std::memcpy(bytes.data(), &netv, sizeof(netv));
        buffer.insert(buffer.end(), bytes.begin(), bytes.end());
    };
    auto write_int64 = [&](int64_t v) {
        uint64_t uv;
        uv = static_cast<uint64_t>(v);
        for (int i = 7; i >= 0; --i) {
            unsigned char byte;
            byte = static_cast<unsigned char>((uv >> (i * 8)) & 0xFFu);
            buffer.push_back(static_cast<char>(byte));
        }
    };
    auto write_string = [&](const std::string& s) {
        int32_t len;
        len = static_cast<int32_t>(s.size());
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
    int pos;
    pos = 0;
}
}
