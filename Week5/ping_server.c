#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <time.h>

#define PORT 8080
#define BUFFER_SIZE 1024
#define LOG_FILE "ping_server.log"

pthread_mutex_t log_mutex;

void log_request(struct sockaddr_in *client_addr, double rtt) {
    pthread_mutex_lock(&log_mutex);
    FILE *log_fp = fopen(LOG_FILE, "a");
    if (log_fp) {
        fprintf(log_fp, "Client: %s:%d, RTT: %.6f ms\n",
                inet_ntoa(client_addr->sin_addr),
                ntohs(client_addr->sin_port),
                rtt);
        fclose(log_fp);
    }
    pthread_mutex_unlock(&log_mutex);
}

void *handle_client(void *arg) {
    int client_sock = *(int *)arg;
    struct sockaddr_in client_addr;
    socklen_t addr_len = sizeof(client_addr);
    getpeername(client_sock, (struct sockaddr *)&client_addr, &addr_len);

    char buffer[BUFFER_SIZE];
    struct timespec start, end;

    clock_gettime(CLOCK_MONOTONIC, &start);
    ssize_t bytes_received = recv(client_sock, buffer, BUFFER_SIZE, 0);
    if (bytes_received > 0) {
        buffer[bytes_received] = '\0';
        send(client_sock, buffer, bytes_received, 0);
        clock_gettime(CLOCK_MONOTONIC, &end);

        double rtt = (end.tv_sec - start.tv_sec) * 1000.0 +
                     (end.tv_nsec - start.tv_nsec) / 1.0e6;
        log_request(&client_addr, rtt);
    }

    close(client_sock);
    free(arg);
    return NULL;
}

int main() {
    int server_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (server_sock < 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    struct sockaddr_in server_addr = {0};
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    if (bind(server_sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("Bind failed");
        exit(EXIT_FAILURE);
    }

    if (listen(server_sock, 5) < 0) {
        perror("Listen failed");
        exit(EXIT_FAILURE);
    }

    printf("Ping server running on port %d...\n", PORT);
    pthread_mutex_init(&log_mutex, NULL);

    while (1) {
        int *client_sock = malloc(sizeof(int));
        *client_sock = accept(server_sock, NULL, NULL);
        if (*client_sock < 0) {
            perror("Accept failed");
            free(client_sock);
            continue;
        }

        pthread_t thread_id;
        pthread_create(&thread_id, NULL, handle_client, client_sock);
        pthread_detach(thread_id);
    }

    close(server_sock);
    pthread_mutex_destroy(&log_mutex);
    return 0;
}
