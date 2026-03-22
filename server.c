#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <arpa/inet.h>

#define PORT 8080
#define MAX_CLIENTS 10
#define BUFFER_SIZE 1024
#define NAME_SIZE 32

typedef struct {
    int fd;
    char name[NAME_SIZE];
} Client;

static Client clients[MAX_CLIENTS];
static int client_count = 0;
static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

void broadcast(const char *msg, int sender_fd) {
    pthread_mutex_lock(&mutex);
    for (int i = 0; i < client_count; i++) {
        if (clients[i].fd != sender_fd) {
            send(clients[i].fd, msg, strlen(msg), 0);
        }
    }
    pthread_mutex_unlock(&mutex);
}

void remove_client(int fd) {
    pthread_mutex_lock(&mutex);
    for (int i = 0; i < client_count; i++) {
        if (clients[i].fd == fd) {
            clients[i] = clients[client_count - 1];
            client_count--;
            break;
        }
    }
    pthread_mutex_unlock(&mutex);
}

void *handle_client(void *arg) {
    int fd = *(int *)arg;
    free(arg);

    char name[NAME_SIZE];
    char buffer[BUFFER_SIZE];
    char message[BUFFER_SIZE + NAME_SIZE + 4];

    // Get client name
    if (recv(fd, name, NAME_SIZE, 0) <= 0) {
        close(fd);
        return NULL;
    }
    name[NAME_SIZE - 1] = '\0';

    // Register client
    pthread_mutex_lock(&mutex);
    if (client_count < MAX_CLIENTS) {
        clients[client_count].fd = fd;
        strncpy(clients[client_count].name, name, NAME_SIZE);
        client_count++;
    }
    pthread_mutex_unlock(&mutex);

    // Announce join
    snprintf(message, sizeof(message), "*** %s joined the chat ***\n", name);
    printf("%s", message);
    broadcast(message, fd);

    // Read messages
    while (1) {
        int bytes = recv(fd, buffer, BUFFER_SIZE - 1, 0);
        if (bytes <= 0) break;
        buffer[bytes] = '\0';

        snprintf(message, sizeof(message), "[%s]: %s", name, buffer);
        printf("%s", message);
        broadcast(message, fd);
    }

    // Announce leave
    snprintf(message, sizeof(message), "*** %s left the chat ***\n", name);
    printf("%s", message);
    broadcast(message, fd);

    remove_client(fd);
    close(fd);
    return NULL;
}

int main() {
    int server_fd;
    struct sockaddr_in addr;

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) { perror("socket"); exit(1); }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind"); exit(1);
    }

    if (listen(server_fd, MAX_CLIENTS) < 0) {
        perror("listen"); exit(1);
    }

    printf("Chat server running on port %d (max %d clients)\n", PORT, MAX_CLIENTS);

    while (1) {
        struct sockaddr_in client_addr;
        socklen_t addr_len = sizeof(client_addr);
        int client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &addr_len);
        if (client_fd < 0) { perror("accept"); continue; }

        printf("New connection from %s\n", inet_ntoa(client_addr.sin_addr));

        int *fd_ptr = malloc(sizeof(int));
        *fd_ptr = client_fd;

        pthread_t tid;
        pthread_create(&tid, NULL, handle_client, fd_ptr);
        pthread_detach(tid);
    }

    close(server_fd);
    return 0;
}
