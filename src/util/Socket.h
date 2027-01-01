#ifndef ABYSS_SOCKET_H
#define ABYSS_SOCKET_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Sockets of IPv4 that never wait. Addresses are written like "192.168.0.7".
#define SOCKET_ADDRESS_LENGTH 16
#define SOCKET_NOTHING        0    // Nothing could be sent or received now
#define SOCKET_BROKEN         (-1) // The connection is gone

typedef struct Socket Socket;

typedef enum SocketState { SOCKET_STATE_CONNECTING, SOCKET_STATE_OPEN, SOCKET_STATE_BROKEN } SocketState;

// These return NULL on errors. Port zero takes any free one.
Socket     *Socket_Listen(uint16_t port);
Socket     *Socket_Accept(Socket *listener); // NULL if there is nobody
Socket     *Socket_Connect(const char *address, uint16_t port);
SocketState Socket_GetState(Socket *socket); // Of a connection
uint16_t    Socket_GetPort(const Socket *socket);
void        Socket_Destroy(Socket **socket);

// Nothing more will be sent, but what was sent still arrives. The other side sees that the connection ends.
void Socket_FinishSending(Socket *socket);

// Return the number of bytes, SOCKET_NOTHING or SOCKET_BROKEN
int Socket_Send(Socket *socket, const void *data, size_t size);
int Socket_Receive(Socket *socket, void *data, size_t size);

// Single packets without a connection, which may get lost. Sending to NULL reaches the whole local network.
Socket *Socket_OpenPackets(uint16_t port);
bool    Socket_SendPacket(Socket *socket, const char *address, uint16_t port, const void *data, size_t size);
int Socket_ReceivePacket(Socket *socket, void *data, size_t size, char address[SOCKET_ADDRESS_LENGTH], uint16_t *port);

// iPads neither send nor get what is meant for the whole network, and neither do some routers. So this goes to every
// address that only differs from the own one in the last number, which is all of a usual home network.
void Socket_SendPacketToEach(Socket *socket, uint16_t port, const void *data, size_t size);

void Socket_Wait(int milliseconds); // For those who have to wait for an answer before they end
void Socket_GetDeviceName(char *name, size_t size);

bool Socket_GetOwnAddress(char address[SOCKET_ADDRESS_LENGTH]); // In the local network, false without one

#endif // ABYSS_SOCKET_H
