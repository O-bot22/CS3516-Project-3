#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <cs3516sock_patched.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8080
#define BUFFER_SIZE 1024

int main() {
    int sockfd = create_cs3516_socket("127.0.0.102");
    char buffer[BUFFER_SIZE];
    struct sockaddr_in server_addr, client_addr;
    socklen_t addr_len = sizeof(client_addr);

    // 2. Configure server address structure
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY; // Listen on all network interfaces
    server_addr.sin_port = htons(PORT);       // Convert port to network byte order

    // 3. Bind the socket to the port
    if (bind(sockfd, (const struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("Bind failed");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    printf("UDP Receiver listening on port %d...\n", PORT);

    // 4. Wait for an incoming message (blocking call)
    int n = cs3516_recv(sock, buf, sizeof(buf));
    
    if (n < 0) {
        perror("recvfrom failed");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    buffer[n] = '\0'; // Null-terminate the received data
    printf("Received from %s:%d -> %s\n",
           inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port), buffer);

    // 5. Optional: Send a reply back to the sender
    const char *reply = "Message received!";
    sendto(sockfd, reply, strlen(reply), 0,
           (const struct sockaddr *)&client_addr, addr_len);

    close(sockfd);
    return 0;
}
