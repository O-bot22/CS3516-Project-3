#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define SERVER_IP "127.0.0.1"
#define PORT 8080
#define BUFFER_SIZE 1024

int main() {
    int sockfd = create_cs3516_socket_on("127.0.0.101");
    char buffer[BUFFER_SIZE];
    struct sockaddr_in server_addr;
    socklen_t addr_len = sizeof(server_addr);

    // 2. Configure destination address
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    inet_pton(AF_INET, SERVER_IP, &server_addr.sin_addr);

    // 3. Send the message
    const char *message = "Hello over UDP!";
    if (sendto(sockfd, message, strlen(message), 0,
               (const struct sockaddr *)&server_addr, addr_len) < 0) {
        perror("sendto failed");
        close(sockfd);
        exit(EXIT_FAILURE);
    }
    printf("Message sent.\n");

    // 4. Optional: Wait for a reply
    int n = cs3516_send(sock, msg, sizeof(msg), "127.0.0.102");

    if (n >= 0) {
        buffer[n] = '\0';
        printf("Server reply: %s\n", buffer);
    }

    close(sockfd);
    return 0;
}
