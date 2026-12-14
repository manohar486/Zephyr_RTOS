#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#define RX_SIZE 512U
#define TX_SIZE 128U

static int send_all(int fd, const char *data, size_t length)
{
    size_t sent = 0U;

    while (sent < length) {
        ssize_t ret = send(fd, data + sent, length - sent, 0);

        if (ret < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }

        if (ret == 0) {
            return -1;
        }

        sent += (size_t)ret;
    }

    return 0;
}

int main(int argc, char **argv)
{
    int fd;
    struct sockaddr_in address = {0};
    struct timeval timeout = {
        .tv_sec = 5,
        .tv_usec = 0
    };

    if (argc != 3) {
        fprintf(stderr, "Usage: %s <STM32_IP> <PORT>\n", argv[0]);
        return 2;
    }

    fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        perror("socket");
        return 1;
    }

    address.sin_family = AF_INET;
    address.sin_port = htons((uint16_t)atoi(argv[2]));

    if (inet_pton(AF_INET, argv[1], &address.sin_addr) != 1) {
        fprintf(stderr, "Invalid IP address\n");
        close(fd);
        return 2;
    }

    if (connect(fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("connect");
        close(fd);
        return 1;
    }

    (void)setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO,
                     &timeout, sizeof(timeout));

    printf("Connected to STM32 TCP server. Enter commands; /quit exits.\n");

    for (;;) {
        char line[TX_SIZE];
        char rx[RX_SIZE];
        size_t used = 0U;

        printf("cmd> ");
        fflush(stdout);

        if (fgets(line, sizeof(line), stdin) == NULL) {
            break;
        }

        if (strncmp(line, "/quit", 5U) == 0) {
            break;
        }

        size_t length = strlen(line);
        if (length == 0U) {
            continue;
        }

        if (line[length - 1U] != '\n') {
            fprintf(stderr, "Command too long; maximum %u characters.\n",
                    (unsigned int)(sizeof(line) - 2U));
            continue;
        }

        if (send_all(fd, line, length) != 0) {
            perror("send");
            break;
        }

        /*
         * TCP is a byte stream: one recv() is not guaranteed to return
         * the complete application response. Read through newline.
         */
        while (used < sizeof(rx) - 1U) {
            ssize_t count = recv(fd, rx + used,
                                 sizeof(rx) - 1U - used, 0);

            if (count > 0) {
                used += (size_t)count;
                rx[used] = '\0';

                if (memchr(rx, '\n', used) != NULL) {
                    break;
                }
                continue;
            }

            if (count == 0) {
                printf("Server closed connection.\n");
                close(fd);
                return 0;
            }

            if ((errno == EAGAIN) || (errno == EWOULDBLOCK)) {
                if (used == 0U) {
                    printf("No response (timeout).\n");
                }
                break;
            }

            if (errno == EINTR) {
                continue;
            }

            perror("recv");
            close(fd);
            return 1;
        }

        if (used > 0U) {
            rx[used] = '\0';
            printf("STM32: %s", rx);
            if (rx[used - 1U] != '\n') {
                putchar('\n');
            }
        }
    }

    close(fd);
    return 0;
}
