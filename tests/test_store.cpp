// Integration tests for mini-redis.
//
// These tests spawn the real `mini-redis` server binary, connect to it over
// TCP, and exercise the SET / GET / DEL commands end-to-end.
//
// IMPORTANT: the wire protocol below is an ASSUMPTION. The server does not yet
// implement a key-value protocol, so everything the tests expect lives in the
// "PROTOCOL" section right below. As you implement the server, adjust these few
// constants/helpers to match what you actually send and receive — the rest of
// the file (spawning, sockets, teardown) should not need to change.
//
// Protocol: Redis RESP (inline array encoding)
//
//     SET key val  ->  *3\r\n$3\r\nSET\r\n$<klen>\r\n<key>\r\n$<vlen>\r\n<val>\r\n
//     GET key      ->  *2\r\n$3\r\nGET\r\n$<klen>\r\n<key>\r\n
//     DEL key      ->  *2\r\n$3\r\nDEL\r\n$<klen>\r\n<key>\r\n
//
// Expected replies:
//     SET  ->  +OK\r\n
//     GET  ->  $<vlen>\r\n<value>\r\n   (exists) | $-1\r\n (missing)
//     DEL  ->  :<count>\r\n

#include <gtest/gtest.h>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include <chrono>
#include <csignal>
#include <cstring>
#include <string>
#include <thread>

#include "../src/command_parser.hpp"
#include "../src/command.hpp"
#include "../src/store.hpp"

// ---------------------------------------------------------------------------
// PROTOCOL — edit this section to match your server.
// ---------------------------------------------------------------------------
namespace proto {

// Port the test server listens on. The fixture passes this to the binary as
// argv[1], so your server must honour the port argument (server.cpp currently
// hardcodes 8080 in run() — make it use the constructor's port).
constexpr int kPort = 6399;

// Encode a single RESP bulk string: $<len>\r\n<data>\r\n
static inline std::string bulk(const std::string& s) {
    return "$" + std::to_string(s.size()) + "\r\n" + s + "\r\n";
}

// Build RESP array commands.
inline std::string set(const std::string& key, const std::string& value) {
    return "*3\r\n" + bulk("SET") + bulk(key) + bulk(value);
}
inline std::string get(const std::string& key) {
    return "*2\r\n" + bulk("GET") + bulk(key);
}
inline std::string del(const std::string& key) {
    return "*2\r\n" + bulk("DEL") + bulk(key);
}

// Expected replies (RESP).
inline std::string okReply()                        { return "+OK\r\n"; }
inline std::string valueReply(const std::string& v) { return bulk(v); }
inline std::string nilReply()                       { return "$-1\r\n"; }
inline std::string delReply(int n)                  { return ":" + std::to_string(n) + "\r\n"; }

}  // namespace proto

// ---------------------------------------------------------------------------
// Path to the built server binary, injected by CMake (see tests/CMakeLists.txt).
// Falls back to a relative path if the macro is not defined.
// ---------------------------------------------------------------------------
#ifndef MINI_REDIS_BINARY
#define MINI_REDIS_BINARY "./src/mini-redis"
#endif

namespace {

// A blocking TCP client. Connects on construction, closes on destruction.
class Client {
public:
    explicit Client(int port) {
        fd_ = ::socket(AF_INET, SOCK_STREAM, 0);
        EXPECT_GE(fd_, 0) << "socket() failed: " << std::strerror(errno);

        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(static_cast<uint16_t>(port));
        ::inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

        int rc = ::connect(fd_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));
        EXPECT_EQ(rc, 0) << "connect() failed: " << std::strerror(errno);
    }

    ~Client() {
        if (fd_ >= 0) ::close(fd_);
    }

    Client(const Client&) = delete;
    Client& operator=(const Client&) = delete;

    void send(const std::string& data) {
        ssize_t sent = ::write(fd_, data.data(), data.size());
        EXPECT_EQ(static_cast<size_t>(sent), data.size())
            << "write() failed: " << std::strerror(errno);
    }

    // Reads whatever the server sends back, up to `maxBytes`. Returns the raw
    // bytes. Uses a single read(); fine for these small replies.
    std::string recv(size_t maxBytes = 4096) {
        std::string buf(maxBytes, '\0');
        ssize_t n = ::read(fd_, buf.data(), buf.size());
        if (n <= 0) return {};
        buf.resize(static_cast<size_t>(n));
        return buf;
    }

    // Convenience: send a command and read the reply in one shot.
    std::string request(const std::string& cmd) {
        send(cmd);
        return recv();
    }

private:
    int fd_ = -1;
};

// Spawns and supervises the mini-redis server process for a test run.
class ServerProcess {
public:
    explicit ServerProcess(int port) : port_(port) {
        pid_ = ::fork();
        // Note: EXPECT (not ASSERT) here — ASSERT expands to `return`, which is
        // illegal inside a constructor.
        EXPECT_GE(pid_, 0) << "fork() failed: " << std::strerror(errno);
        if (pid_ < 0) return;

        if (pid_ == 0) {
            // Child: silence the server's stdout/stderr so test output stays
            // clean, then exec the binary with the test port as argv[1].
            std::string portStr = std::to_string(port_);
            ::execl(MINI_REDIS_BINARY, MINI_REDIS_BINARY, portStr.c_str(),
                    static_cast<char*>(nullptr));
            // If execl returns, it failed.
            std::perror("execl(" MINI_REDIS_BINARY ")");
            _exit(127);
        }

        // Parent: wait until the port is accepting connections.
        EXPECT_TRUE(waitUntilReady())
            << "server did not start listening on port " << port_;
    }

    ~ServerProcess() {
        if (pid_ > 0) {
            ::kill(pid_, SIGTERM);
            int status = 0;
            ::waitpid(pid_, &status, 0);
        }
    }

    ServerProcess(const ServerProcess&) = delete;
    ServerProcess& operator=(const ServerProcess&) = delete;

private:
    // Polls the port for up to ~5s, returning true once a connection succeeds.
    bool waitUntilReady() {
        using namespace std::chrono;
        auto deadline = steady_clock::now() + seconds(5);
        while (steady_clock::now() < deadline) {
            int fd = ::socket(AF_INET, SOCK_STREAM, 0);
            if (fd >= 0) {
                sockaddr_in addr{};
                addr.sin_family = AF_INET;
                addr.sin_port = htons(static_cast<uint16_t>(port_));
                ::inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);
                int rc = ::connect(fd, reinterpret_cast<sockaddr*>(&addr),
                                   sizeof(addr));
                ::close(fd);
                if (rc == 0) return true;
            }
            std::this_thread::sleep_for(milliseconds(50));
        }
        return false;
    }

    int port_;
    pid_t pid_ = -1;
};

// Fixture: one server process shared across the tests in this file.
class StoreTest : public ::testing::Test {
protected:
    static void SetUpTestSuite() {
        // Ignore SIGPIPE so a server-side disconnect can't kill the test runner.
        ::signal(SIGPIPE, SIG_IGN);
        server_ = new ServerProcess(proto::kPort);
    }

    static void TearDownTestSuite() {
        delete server_;
        server_ = nullptr;
    }

    static ServerProcess* server_;
};

ServerProcess* StoreTest::server_ = nullptr;

class CommandParserTest : public ::testing::Test {
	
};

class BasicStoreTest : public ::testing::Test {
	
};

// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

TEST_F(StoreTest, SetReturnsOk) {
    Client c(proto::kPort);
    EXPECT_EQ(c.request(proto::set("name", "tiago")), proto::okReply());
}

TEST_F(StoreTest, GetReturnsStoredValue) {
    Client c(proto::kPort);
    ASSERT_EQ(c.request(proto::set("lang", "cpp")), proto::okReply());
    EXPECT_EQ(c.request(proto::get("lang")), proto::valueReply("cpp"));
}

TEST_F(StoreTest, GetMissingKeyReturnsNil) {
    Client c(proto::kPort);
    EXPECT_EQ(c.request(proto::get("does-not-exist")), proto::nilReply());
}

TEST_F(StoreTest, SetOverwritesExistingValue) {
    Client c(proto::kPort);
    ASSERT_EQ(c.request(proto::set("counter", "1")), proto::okReply());
    ASSERT_EQ(c.request(proto::set("counter", "2")), proto::okReply());
    EXPECT_EQ(c.request(proto::get("counter")), proto::valueReply("2"));
}

TEST_F(StoreTest, DelRemovesKey) {
    Client c(proto::kPort);
    ASSERT_EQ(c.request(proto::set("temp", "value")), proto::okReply());
    EXPECT_EQ(c.request(proto::del("temp")), proto::delReply(1));
    EXPECT_EQ(c.request(proto::get("temp")), proto::nilReply());
}

TEST_F(StoreTest, DelMissingKeyReturnsZero) {
    Client c(proto::kPort);
    EXPECT_EQ(c.request(proto::del("never-set")), proto::delReply(0));
}

TEST_F(StoreTest, ValuesPersistAcrossConnections) {
    {
        Client writer(proto::kPort);
        ASSERT_EQ(writer.request(proto::set("shared", "hello")), proto::okReply());
    }
    // New connection should still see the value (state lives in the server).
    Client reader(proto::kPort);
    EXPECT_EQ(reader.request(proto::get("shared")), proto::valueReply("hello"));
}

TEST_F(CommandParserTest, CommandParserBasic) {
	CommandParser cmdp("*3\r\n$3\r\nSET\r\n$8\r\ngreeting\r\n$11\r\nhello world\r\n");

	Command cmd(cmdp.get_parsed_arguments());
	
	EXPECT_EQ(cmd.type, CommandType::SET);
	EXPECT_EQ(cmd.key, "greeting");
	EXPECT_EQ(cmd.val, "hello world");
}


TEST_F(BasicStoreTest, BasicStoreTest) {
	Store store;

	auto val = store.get("123");
	EXPECT_EQ(val, std::nullopt);
	store.set("123", "123");
	val = store.get("123");
	EXPECT_EQ(val, "123");
	store.del("123");
	val = store.get("123");
	EXPECT_EQ(val, std::nullopt);
}

}  // namespace
