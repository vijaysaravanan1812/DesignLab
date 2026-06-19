#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <time.h>

#include <arpa/inet.h>
#include <netinet/in.h>
#include<sys/socket.h>

#define PORT 8081
#define BUFFER_SIZE 1024
#define LOG_FILE "log.txt"

pthread_mutex_t log_mutex = PTHREAD_MUTEX_INITIALIZER;

void get_timestamp(char *timestamp)
{
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);
    strftime(timestamp, 25, "%Y-%m-%d %H:%M:%S", tm_info);
}

void log_message(const char *client_ip, const char *message)
{
    char timestamp[25];
    get_timestamp(timestamp);

    pthread_mutex_lock(&log_mutex);

    FILE *log_file = fopen(LOG_FILE, "a");
    if (log_file == NULL)
    {
        perror("Failed to open log file");
        pthread_mutex_unlock(&log_mutex);
        return;
    }

    fprintf(log_file, "[%s] %s - %s\n", timestamp, client_ip, message);
    fclose(log_file);

    pthread_mutex_unlock(&log_mutex);
}
void *handle_client(void *arg)
{
    int new_socket = *(int *)arg;
    struct sockaddr_in client_addr;
    socklen_t addrlen = sizeof(client_addr);
    char buffer[BUFFER_SIZE];
    char client_ip[INET_ADDRSTRLEN];

    getpeername(new_socket, (struct sockaddr *)&client_addr, &addrlen);
    inet_ntop(AF_INET, &(client_addr.sin_addr), client_ip, INET_ADDRSTRLEN);

    while (1)
    {
        int valread = read(new_socket, buffer, BUFFER_SIZE);
        if (valread <= 0)
        {
            perror("Read error or connection closed");
            close(new_socket);
            return NULL;
        }

        buffer[valread] = '\0';

        log_message(client_ip, buffer);

        send(new_socket, "Message received", 16, 0);

        if (strcmp(buffer, "exit") == 0)
        {
            printf("Exit command received from client %s. Closing connection.\n", client_ip);
            break;
        }
    }

    close(new_socket);
    return NULL;
}

int main()
{
    int server_fd, new_socket;
    struct sockaddr_in address;
    int addrlen = sizeof(address);

    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0)
    {
        perror("Socket failed");
        exit(EXIT_FAILURE);
    }

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0)
    {
        perror("Bind failed");
        exit(EXIT_FAILURE);
    }

    if (listen(server_fd, 3) < 0)
    {
        perror("Listen failed");
        exit(EXIT_FAILURE);
    }

    printf("Server is listening on port %d...\n", PORT);

    while (1)
    {
        if ((new_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t *)&addrlen)) < 0)
        {
            perror("Accept failed");
            continue;
        }

        pthread_t client_thread;
        if (pthread_create(&client_thread, NULL, handle_client, &new_socket) != 0)
        {
            perror("Failed to create thread");
            close(new_socket);
        }
        else
        {

            pthread_detach(client_thread);
        }
    }

    close(server_fd);
    return 0;
}
