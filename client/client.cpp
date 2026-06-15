#include <iostream>
#include <string>
#include <cstring>

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #include <windows.h>
    #pragma comment(lib, "ws2_32.lib")
    #define close closesocket
    #define popen _popen
    #define pclose _pclose
#else
    #include <unistd.h>
    #include <arpa/inet.h>
    #include <sys/socket.h>
#endif

#define PORT 5555

int main() {
#ifdef _WIN32
    WSADATA wsa;
    WSAStartup(MAKEWORD(2,2), &wsa);
    SetConsoleTitleA("Company Client");
#endif

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

    std::cout << "Connecting..." << std::endl;
    if (connect(sock, (sockaddr*)&addr, sizeof(addr)) != 0) {
        std::cerr << "Connection failed" << std::endl;
        return 1;
    }

    std::cout << "Connected successfully. Waiting for commands..." << std::endl;

    char buffer[16384];
    while (true) {
        memset(buffer, 0, sizeof(buffer));
        int bytes = recv(sock, buffer, sizeof(buffer)-1, 0);
        if (bytes <= 0) break;

        std::string cmd(buffer, bytes);
        cmd.erase(cmd.find_last_not_of("\r\n") + 1);

        std::cout << "Running: " << cmd << std::endl;

        FILE* pipe = popen(cmd.c_str(), "r");
        std::string result = "";
        if (pipe) {
            char line[1024];
            while (fgets(line, sizeof(line), pipe)) {
                result += line;
            }
            pclose(pipe);
        } else {
            result = "Command failed.\n";
        }

        send(sock, result.c_str(), result.length(), 0);
    }

    close(sock);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}
