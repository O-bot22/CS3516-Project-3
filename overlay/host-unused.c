// Each packet's payload is at most 1,000 bytes. Fragmentation does not occur, and packets use no IP options.
// Type of service, fragmentation flags, fragmentation offset and both checksums are zero.
// The IPv4 and UDP length fields are set from the packet size. The IPv4 header length field is 5 and the protocol field is 17.
// The TTL starts at the value in the configuration file and each router decrements it.
// The sending host sets the identification field to 0 for the first packet to a given destination and adds 1 for each later packet to that destination.
// All multi-byte header fields, and the 32-bit file size sent at the start of a transfer, are in network byte order. A Wireshark capture will show you if you got this wrong.

#include "config.h"
#include "config.c"
#include "packet.c"
#include "cs3516sock_patched.h"

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <arpa/inet.h>
#include <netinet/ip.h>
#include <netinet/udp.h>


int host_main(struct config *cfg, const char *my_ip, char role) {
    if(role == 's'){
        // sender
        
        // use lab2 to build the header
        unsigned char pkt[1028];
        // use the overlay addresses
        int len = build_packet(pkt, my_ip, "10.1.0.2", 3, 62, 5000, 6000, "HELLO", 5);
        for (int i = 0; i < len; i++) {
            if (i % 8 == 0) printf("\n%04x ", i);
            printf(" %02x", pkt[i]);
        }
        printf("\n");
        
        // send packets from our address
        // each router is on a different loopback address, 101, 102, or 103
        int sock = create_cs3516_socket_on("127.0.0.101");

        // char msg[] = "HELLO";
        // send message to our router
        int n = cs3516_send(sock, pkt, len, inet_addr("127.0.0.101"));

        if (n < 0) {
            perror("cs3516_send");
            return 1;
        }
        printf("sent %d bytes\n", n);
        return 0;
    } else if (role == 'r'){
        // reciever
        printf("Creating socket...\n");

        int sock = create_cs3516_socket_on("127.0.0.102");
        char buf[1100];
        // wait for one packet with cs3516_recv and keep the number of bytes it returns
        int n = cs3516_recv(sock, buf, sizeof buf);
        if (n < 0) {
            perror("cs3516_recv");
            return 1;
        }
        printf("received %d bytes\n", n);

        return parse_packet(buf, (size_t)n) == 0 ? 0 : 1;
    } else {
        fprintf(stderr, "invalid role\n");
        return 1;
    }
}