#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <time.h>

#define BUFFER_SIZE 1024

void ping_server(const char *server_ip, int port, int num_pings, int interval) {
    struct sockaddr_in server_addr;
    char buffer[BUFFER_SIZE];
    struct timespec start, end;

    for (int i = 0; i < num_pings; i++) {
        int sock = socket(AF_INET, SOCK_STREAM, 0);
        if (sock < 0) {
            perror("Socket creation failed");
            exit(EXIT_FAILURE);
        }

        server_addr.sin_family = AF_INET;
        server_addr.sin_port = htons(port);
        inet_pton(AF_INET, server_ip, &server_addr.sin_addr);

        if (connect(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
            perror("Connection failed");
            close(sock);
            continue;
        }

        snprintf(buffer, BUFFER_SIZE, "Ping %d", i + 1);
        clock_gettime(CLOCK_MONOTONIC, &start);
        send(sock, buffer, strlen(buffer), 0);

        ssize_t bytes_received = recv(sock, buffer, BUFFER_SIZE, 0);
        clock_gettime(CLOCK_MONOTONIC, &end);

        if (bytes_received > 0) {
            buffer[bytes_received] = '\0';
            double rtt = (end.tv_sec - start.tv_sec) * 1000.0 +
                         (end.tv_nsec - start.tv_nsec) / 1.0e6;
            printf("Received: %s | RTT: %.6f ms\n", buffer, rtt);
        } else {
            printf("No response from server\n");
        }

        close(sock);
        sleep(interval);
    }
}

int main(int argc, char *argv[]) {
    if (argc != 5) {
        fprintf(stderr, "Usage: %s <server_ip> <port> <num_pings> <interval>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    const char *server_ip = argv[1];
    int port = atoi(argv[2]);
    int num_pings = atoi(argv[3]);
    int interval = atoi(argv[4]);

    ping_server(server_ip, port, num_pings, interval);
    return 0;
}
