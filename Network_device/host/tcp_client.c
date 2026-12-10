/*
 * Linux TCP client for Ubuntu.
 *
 * Usage:
 *   ./tcp_client
 *   ./tcp_client 10.131.48.110 8080
 */

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define DEFAULT_SERVER_IP   "10.131.48.110"
#define DEFAULT_SERVER_PORT 8080
#define INPUT_SIZE          512

static int send_all(int socket_fd, const char *data, size_t length)
{
    size_t sent = 0U;

    while (sent < length) {
        ssize_t result = send(socket_fd, data + sent, length - sent,
                              MSG_NOSIGNAL);
        if (result < 0) {
            if (errno == EINTR) {
                continue;
            }
            perror("send");
            return -1;
        }
        if (result == 0) {
            fprintf(stderr, "Connection closed while sending\n");
            return -1;
        }
        sent += (size_t)result;
    }

    return 0;
}

int main(int argc, char *argv[])
{
    const char *server_ip = DEFAULT_SERVER_IP;
    int server_port = DEFAULT_SERVER_PORT;
    int socket_fd;
    struct sockaddr_in server_address;
    char input[INPUT_SIZE];

    if (argc >= 2) {
        server_ip = argv[1];
    }
    if (argc >= 3) {
        server_port = atoi(argv[2]);
    }

    socket_fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (socket_fd < 0) {
        perror("socket");
        return 1;
    }

    memset(&server_address, 0, sizeof(server_address));
    server_address.sin_family = AF_INET;
    server_address.sin_port = htons((uint16_t)server_port);

    if (inet_pton(AF_INET, server_ip, &server_address.sin_addr) != 1) {
        fprintf(stderr, "Invalid server IPv4 address: %s\n", server_ip);
        close(socket_fd);
        return 1;
    }

    printf("Connecting to %s:%d...\n", server_ip, server_port);

    if (connect(socket_fd, (struct sockaddr *)&server_address,
                sizeof(server_address)) < 0) {
        perror("connect");
        close(socket_fd);
        return 1;
    }

    printf("Connected. Type a message and press Enter.\n");
    printf("Type /quit to close the connection.\n");

    while (fgets(input, sizeof(input), stdin) != NULL) {
        if (strcmp(input, "/quit\n") == 0 ||
            strcmp(input, "/quit") == 0) {
            break;
        }

        /* The STM32 parser uses newline as the message delimiter. */
        size_t length = strlen(input);
        if (length == 0U) {
            continue;
        }
        if (input[length - 1U] != '\n') {
            if (length < sizeof(input) - 1U) {
                input[length++] = '\n';
                input[length] = '\0';
            }
        }

        if (send_all(socket_fd, input, length) < 0) {
            break;
        }
    }

    shutdown(socket_fd, SHUT_RDWR);
    close(socket_fd);
    printf("TCP client disconnected.\n");

    return 0;
}
