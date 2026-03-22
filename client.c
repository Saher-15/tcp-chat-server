#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <arpa/inet.h>

#define PORT 8080
#define BUFFER_SIZE 1024
#define NAME_SIZE 32

int sock_fd;

void *receive_messages(void *arg __attribute__((unused))) {
    char buffer[BUFFER_SIZE];
    while (1) {
        int bytes = recv(sock_fd, buffer, BUFFER_SIZE - 1, 0);
        if (bytes <= 0) {
            printf("\nDisconnected from server.\n");
            exit(0);
        }
        buffer[bytes] = '\0';
        printf("%s", buffer);
        fflush(stdout);
    }
    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("Usage: %s <server_ip>\n", argv[0]);
        return 1;
    }

    char name[NAME_SIZE];
    printf("Enter your name: ");
    fgets(name, NAME_SIZE, stdin);
    name[strcspn(name, "\n")] = '\0';

    sock_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_fd < 0) { perror("socket"); exit(1); }

    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);

    if (inet_pton(AF_INET, argv[1], &addr.sin_addr) <= 0) {
        perror("inet_pton"); exit(1);
    }

    if (connect(sock_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("connect"); exit(1);
    }

    // Send name to server
    send(sock_fd, name, NAME_SIZE, 0);
    printf("Connected! Type messages below (Ctrl+C to quit):\n\n");

    // Start receive thread
    pthread_t tid;
    pthread_create(&tid, NULL, receive_messages, NULL);
    pthread_detach(tid);

    // Send messages
    char buffer[BUFFER_SIZE];
    while (fgets(buffer, BUFFER_SIZE, stdin)) {
        if (send(sock_fd, buffer, strlen(buffer), 0) < 0) {
            perror("send"); break;
        }
    }

    close(sock_fd);
    return 0;
}
