#include "Socket.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
// After the one above
#include <ws2tcpip.h>
typedef SOCKET Handle;
typedef int    Length;
#define CLOSE_HANDLE closesocket
#define SEND_FLAGS   0
#else // _WIN32
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>
typedef int       Handle;
typedef socklen_t Length;
#define INVALID_SOCKET (-1)
#define CLOSE_HANDLE   close
#ifdef MSG_NOSIGNAL
#define SEND_FLAGS MSG_NOSIGNAL
#else                // MSG_NOSIGNAL
#define SEND_FLAGS 0 // There is an option for the socket instead
#endif               // MSG_NOSIGNAL
#endif               // _WIN32

#define MAX_WAITING 8

struct Socket {
    Handle      handle;
    SocketState state;
};

static bool Socket__IsStarted(void) {
#ifdef _WIN32
    static bool started = false;
    WSADATA     data;
    started = started || WSAStartup(MAKEWORD(2, 2), &data) == 0; // Windows ends it with the program
    return started;
#else  // _WIN32
    return true;
#endif // _WIN32
}

// Whether the last call only failed because it would have to wait
static bool Socket__WouldWait(void) {
#ifdef _WIN32
    const int error = WSAGetLastError();
    return error == WSAEWOULDBLOCK || error == WSAEINPROGRESS;
#else  // _WIN32
    return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINPROGRESS || errno == EINTR;
#endif // _WIN32
}

static bool Socket__SetOption(Handle handle, int level, int option) {
    const int on = 1;
    return setsockopt(handle, level, option, (const char *)&on, sizeof(on)) == 0;
}

static bool Socket__Prepare(Handle handle) {
#ifdef _WIN32
    u_long on = 1;
    return ioctlsocket(handle, FIONBIO, &on) == 0;
#else // _WIN32
#ifdef SO_NOSIGPIPE
    Socket__SetOption(handle, SOL_SOCKET, SO_NOSIGPIPE);
#endif // SO_NOSIGPIPE
    fcntl(handle, F_SETFD, FD_CLOEXEC);
    return fcntl(handle, F_SETFL, fcntl(handle, F_GETFL, 0) | O_NONBLOCK) == 0;
#endif // _WIN32
}

static Socket *Socket__Create(Handle handle, SocketState state) {
    Socket *result = handle == INVALID_SOCKET ? NULL : malloc(sizeof(Socket));
    if (result == NULL || !Socket__Prepare(handle)) {
        if (handle != INVALID_SOCKET) {
            CLOSE_HANDLE(handle);
        }
        free(result);
        return NULL;
    }
    *result = (Socket){handle, state};
    return result;
}

static struct sockaddr_in Socket__GetAddress(uint32_t address, uint16_t port) {
    struct sockaddr_in result;
    memset(&result, 0, sizeof(result));
    result.sin_family      = AF_INET;
    result.sin_port        = htons(port);
    result.sin_addr.s_addr = htonl(address);
    return result;
}

static Socket *Socket__Bind(int type, uint16_t port) {
    if (!Socket__IsStarted()) {
        return NULL;
    }
    Socket *result = Socket__Create(socket(AF_INET, type, 0), SOCKET_STATE_OPEN);
    if (result == NULL) {
        return NULL;
    }
#ifdef _WIN32
    Socket__SetOption(result->handle, SOL_SOCKET, SO_EXCLUSIVEADDRUSE);
#else  // _WIN32
    if (type == SOCK_STREAM) { // Old connections do not keep the port
        Socket__SetOption(result->handle, SOL_SOCKET, SO_REUSEADDR);
    }
#endif // _WIN32
    const struct sockaddr_in address = Socket__GetAddress(INADDR_ANY, port);
    if (bind(result->handle, (const struct sockaddr *)&address, sizeof(address)) != 0) {
        Socket_Destroy(&result);
    }
    return result;
}

Socket *Socket_Listen(uint16_t port) {
    Socket *result = Socket__Bind(SOCK_STREAM, port);
    if (result != NULL && listen(result->handle, MAX_WAITING) != 0) {
        Socket_Destroy(&result);
    }
    return result;
}

Socket *Socket_Accept(Socket *listener) {
    Socket *result = Socket__Create(accept(listener->handle, NULL, NULL), SOCKET_STATE_OPEN);
    if (result != NULL) {
        Socket__SetOption(result->handle, IPPROTO_TCP, TCP_NODELAY);
    }
    return result;
}

Socket *Socket_Connect(const char *address, uint16_t port) {
    struct sockaddr_in target = Socket__GetAddress(0, port);
    if (!Socket__IsStarted() || inet_pton(AF_INET, address, &target.sin_addr) != 1) {
        return NULL;
    }
    Socket *result = Socket__Create(socket(AF_INET, SOCK_STREAM, 0), SOCKET_STATE_CONNECTING);
    if (result == NULL) {
        return NULL;
    }
    Socket__SetOption(result->handle, IPPROTO_TCP, TCP_NODELAY);
    if (connect(result->handle, (const struct sockaddr *)&target, sizeof(target)) != 0 && !Socket__WouldWait()) {
        Socket_Destroy(&result);
    }
    return result;
}

SocketState Socket_GetState(Socket *socket) {
    if (socket->state != SOCKET_STATE_CONNECTING) {
        return socket->state;
    }
    int    error  = 0;
    Length length = sizeof(error);
#ifdef _WIN32
    // Failed connections are only reported as exceptions there
    fd_set         writable;
    fd_set         failed;
    struct timeval none = {0, 0};
    FD_ZERO(&writable);
    FD_ZERO(&failed);
    FD_SET(socket->handle, &writable);
    FD_SET(socket->handle, &failed);
    const int ready = select(0, NULL, &writable, &failed, &none);
    if (ready == 0) {
        return SOCKET_STATE_CONNECTING;
    }
    if (ready < 0 || FD_ISSET(socket->handle, &failed)) {
        socket->state = SOCKET_STATE_BROKEN;
        return socket->state;
    }
#else  // _WIN32
    struct pollfd wait  = {socket->handle, POLLOUT, 0};
    const int     ready = poll(&wait, 1, 0);
    if (ready == 0 || (ready < 0 && errno == EINTR)) {
        return SOCKET_STATE_CONNECTING;
    }
    if (ready < 0) {
        socket->state = SOCKET_STATE_BROKEN;
        return socket->state;
    }
#endif // _WIN32
    const bool known = getsockopt(socket->handle, SOL_SOCKET, SO_ERROR, (char *)&error, &length) == 0;
    socket->state    = known && error == 0 ? SOCKET_STATE_OPEN : SOCKET_STATE_BROKEN;
    return socket->state;
}

uint16_t Socket_GetPort(const Socket *socket) {
    struct sockaddr_in address = {0};
    Length             length  = sizeof(address);
    return getsockname(socket->handle, (struct sockaddr *)&address, &length) == 0 ? ntohs(address.sin_port) : 0;
}

void Socket_Destroy(Socket **socket) {
    if (*socket != NULL) {
        CLOSE_HANDLE((*socket)->handle);
        free(*socket);
        *socket = NULL;
    }
}

void Socket_FinishSending(Socket *socket) {
#ifdef _WIN32
    shutdown(socket->handle, SD_SEND);
#else  // _WIN32
    shutdown(socket->handle, SHUT_WR);
#endif // _WIN32
}

int Socket_Send(Socket *socket, const void *data, size_t size) {
    const SocketState state = Socket_GetState(socket);
    if (state == SOCKET_STATE_BROKEN) {
        return SOCKET_BROKEN;
    }
    if (size == 0 || state == SOCKET_STATE_CONNECTING) {
        return SOCKET_NOTHING;
    }
    const int count = (int)send(socket->handle, data, size > 65536 ? 65536 : (Length)size, SEND_FLAGS);
    if (count < 0) {
        return Socket__WouldWait() ? SOCKET_NOTHING : SOCKET_BROKEN;
    }
    return count;
}

int Socket_Receive(Socket *socket, void *data, size_t size) {
    const SocketState state = Socket_GetState(socket);
    if (state != SOCKET_STATE_OPEN) {
        return state == SOCKET_STATE_BROKEN ? SOCKET_BROKEN : SOCKET_NOTHING;
    }
    const int count = (int)recv(socket->handle, data, size > 65536 ? 65536 : (Length)size, 0);
    if (count < 0) {
        return Socket__WouldWait() ? SOCKET_NOTHING : SOCKET_BROKEN;
    }
    return count == 0 ? SOCKET_BROKEN : count; // The other side has closed it
}

Socket *Socket_OpenPackets(uint16_t port) {
    Socket *result = Socket__Bind(SOCK_DGRAM, port);
    if (result != NULL) {
        Socket__SetOption(result->handle, SOL_SOCKET, SO_BROADCAST);
    }
    return result;
}

bool Socket_SendPacket(Socket *socket, const char *address, uint16_t port, const void *data, size_t size) {
    struct sockaddr_in target = Socket__GetAddress(INADDR_BROADCAST, port);
    if (address != NULL && inet_pton(AF_INET, address, &target.sin_addr) != 1) {
        return false;
    }
    return sendto(socket->handle, data, (Length)size, SEND_FLAGS, (const struct sockaddr *)&target, sizeof(target)) ==
           (int)size;
}

int Socket_ReceivePacket(Socket *socket, void *data, size_t size, char address[SOCKET_ADDRESS_LENGTH], uint16_t *port) {
    struct sockaddr_in source = {0};
    Length             length = sizeof(source);
    const int count = (int)recvfrom(socket->handle, data, (Length)size, 0, (struct sockaddr *)&source, &length);
    if (count <= 0) {
        return SOCKET_NOTHING; // Errors belong to a single packet, others may still come
    }
    *port = ntohs(source.sin_port);
    return inet_ntop(AF_INET, &source.sin_addr, address, SOCKET_ADDRESS_LENGTH) == NULL ? SOCKET_NOTHING : count;
}

bool Socket_GetOwnAddress(char address[SOCKET_ADDRESS_LENGTH]) {
    // Choosing a target for packets sends nothing, but tells which of the own addresses would be used
    Socket            *probe  = Socket__Bind(SOCK_DGRAM, 0);
    struct sockaddr_in target = Socket__GetAddress(0x0AFFFFFE, 9);
    struct sockaddr_in own    = {0};
    Length             length = sizeof(own);
    const bool         result = probe != NULL &&
                        connect(probe->handle, (const struct sockaddr *)&target, sizeof(target)) == 0 &&
                        getsockname(probe->handle, (struct sockaddr *)&own, &length) == 0 && own.sin_addr.s_addr != 0 &&
                        inet_ntop(AF_INET, &own.sin_addr, address, SOCKET_ADDRESS_LENGTH) != NULL;
    Socket_Destroy(&probe);
    return result;
}

void Socket_SendPacketToEach(Socket *socket, uint16_t port, const void *data, size_t size) {
    char  own[SOCKET_ADDRESS_LENGTH];
    char  address[SOCKET_ADDRESS_LENGTH + 4];
    char *last = Socket_GetOwnAddress(own) ? strrchr(own, '.') : NULL;
    if (last == NULL) {
        return;
    }
    *last = '\0';
    for (int i = 1; i < 255; i++) {
        snprintf(address, sizeof(address), "%s.%d", own, i);
        Socket_SendPacket(socket, address, port, data, size);
    }
}

void Socket_Wait(int milliseconds) {
#ifdef _WIN32
    Sleep((DWORD)milliseconds);
#else  // _WIN32
    nanosleep(&(struct timespec){milliseconds / 1000, (milliseconds % 1000) * 1000000L}, NULL);
#endif // _WIN32
}

void Socket_GetDeviceName(char *name, size_t size) {
#ifdef ABYSS_IOS
    snprintf(name, size, "iPad"); // The system does not tell the real one
#else                             // ABYSS_IOS
    char host[256] = "";
    if (!Socket__IsStarted() || gethostname(host, sizeof(host) - 1) != 0 || host[0] == '\0') {
        snprintf(host, sizeof(host), "Computer");
    }
    host[strcspn(host, ".")] = '\0';
    snprintf(name, size, "%.*s", (int)size - 1, host);
#endif                            // ABYSS_IOS
}
