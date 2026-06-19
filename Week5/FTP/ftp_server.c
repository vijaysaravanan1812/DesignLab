#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/types.h>
#include <dirent.h>
#include <fcntl.h>

#define PORT 8080
#define MAX_CLIENTS 5
#define BUFFER_SIZE 1024

void *handle_client(void *socket_desc);

int main() {
    int server_fd, new_socket, *new_sock;
    struct sockaddr_in address;
    int addrlen = sizeof(address);

    // Create socket
    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
        perror("Socket failed");
        exit(EXIT_FAILURE);
    }

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    // Bind socket
    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("Bind failed");
        exit(EXIT_FAILURE);
    }

    // Start listening
    if (listen(server_fd, MAX_CLIENTS) < 0) {
        perror("Listen failed");
        exit(EXIT_FAILURE);
    }

    printf("Server listening on port %d\n", PORT);

    // Accept clients
    while ((new_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen))) {
        pthread_t client_thread;
        new_sock = malloc(1);
        *new_sock = new_socket;

        if (pthread_create(&client_thread, NULL, handle_client, (void*) new_sock) < 0) {
            perror("Could not create thread");
            free(new_sock);
        }
    }

    close(server_fd);
    return 0;
}

void *handle_client(void *socket_desc) {
    int sock = *(int*)socket_desc;
    char buffer[BUFFER_SIZE];
    ssize_t read_size;

    while ((read_size = recv(sock, buffer, sizeof(buffer), 0)) > 0) {
        buffer[read_size] = '\0';
        printf("Received command: %s\n", buffer);

        char command[100], filename[100];
        sscanf(buffer, "%s %s", command, filename);

        if (strcmp(command, "put") == 0) {
            FILE *fp = fopen(filename, "wb");
            if (!fp) {
                perror("File open error");
                continue;
            }
            char file_buffer[BUFFER_SIZE];
            int bytes_received;
            while ((bytes_received = recv(sock, file_buffer, sizeof(file_buffer), 0)) > 0) {
                fwrite(file_buffer, 1, bytes_received, fp);
                if (bytes_received < BUFFER_SIZE)
                    break;
            }
            fclose(fp);
            send(sock, "Upload complete", 15, 0);
        } 
        else if (strcmp(command, "get") == 0) {
            FILE *fp = fopen(filename, "rb");
            if (!fp) {
                send(sock, "File not found", 14, 0);
                continue;
            }
            char file_buffer[BUFFER_SIZE];
            int bytes_read;
            while ((bytes_read = fread(file_buffer, 1, sizeof(file_buffer), fp)) > 0) {
                send(sock, file_buffer, bytes_read, 0);
            }
            fclose(fp);
        } 
        else if (strcmp(command, "cd") == 0) {
            if (chdir(filename) == 0)
                send(sock, "Directory changed", 17, 0);
            else
                send(sock, "Directory change failed", 23, 0);
        } 
        else if (strcmp(command, "ls") == 0) {
            DIR *dir;
            struct dirent *entry;
            char list_buffer[BUFFER_SIZE] = "";
            if ((dir = opendir(".")) != NULL) {
                while ((entry = readdir(dir)) != NULL) {
                    strcat(list_buffer, entry->d_name);
                    strcat(list_buffer, "\n");
                }
                closedir(dir);
            }
            send(sock, list_buffer, strlen(list_buffer), 0);
        } 
        else if (strcmp(command, "close") == 0) {
            break;
        } 
        else {
            send(sock, "Invalid command", 15, 0);
        }
    }

    printf("Client disconnected\n");
    close(sock);
    free(socket_desc);
    pthread_exit(NULL);
}
