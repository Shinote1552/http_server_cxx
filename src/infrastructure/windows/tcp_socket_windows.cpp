#include "../tcp_socket.hpp"

#include <WinSock2.h>
#include <WS2tcpip.h>
#include <cstdlib>
#include <iostream>
#include <span>


// локальная видимость без обьявления static
namespace {
struct WinsockInit{
    WinsockInit(){
        WSADATA wsaData;
        if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
            std::cerr << "WSAStartup failed\n";
            std::exit(1);
        }
    };  
    
    ~WinsockInit(){
        WSACleanup();
    };
}winsockInit;
}

struct TcpSocket::Impl {

    // SOCKET это буквально UINT_PTR лол
    // INVALID_SOCKET это макс граница числа unsigned __int64 (~0)
    SOCKET socket = INVALID_SOCKET;
    bool listening = false;

    ~Impl(){
        if(socket != INVALID_SOCKET){
            closesocket(socket);
        }
    };
};