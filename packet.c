#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <arpa/inet.h>
#include <netinet/ip.h>
#include <netinet/udp.h>

struct parsed {
    char src[INET_ADDRSTRLEN];
    char dst[INET_ADDRSTRLEN];
    uint16_t ident;
    uint8_t ttl;
    uint16_t source_port;
    uint16_t dest_port;
    const unsigned char *payload;
    size_t payload_len;
};

int build_packet(unsigned char *buf, const char *src, const char *dst,
                 uint16_t ident, uint8_t ttl, uint16_t sport, uint16_t dport,
                 const char *payload, int plen) {
    struct iphdr  *ip  = (struct iphdr *)buf;
    struct udphdr *udp = (struct udphdr *)(buf + sizeof(struct iphdr));
    memset(buf, 0, sizeof(struct iphdr) + sizeof(struct udphdr));  /* zero: tos, flags, offset, checksums */

    /* TODO 1: fill in the IPv4 header: version, ihl (header length in 32-bit words),
     *         tot_len (whole packet length), id (the ident), ttl, protocol (UDP is 17).
     *         saddr and daddr are already set for you below. */
    ip->version = 4;
    ip->ihl = 5;
    ip->tot_len = htons(sizeof(struct iphdr) + sizeof(struct udphdr) + plen);
    ip->id = htons(ident);
    ip->ttl = ttl;
    ip->protocol = IPPROTO_UDP;

    ip->saddr = inet_addr(src);   /* already network order */
    ip->daddr = inet_addr(dst);

    /* TODO 2: fill in the UDP header: source port, dest port, len (UDP header + payload). */
    udp->source = htons(sport);
    udp->dest = htons(dport);
    udp->len = htons(sizeof(struct udphdr) + plen);

    memcpy(buf + sizeof(struct iphdr) + sizeof(struct udphdr), payload, plen);
    return sizeof(struct iphdr) + sizeof(struct udphdr) + plen;
}

int parse_packet(const char *buffer, size_t received_len, struct parsed *out) {
    if (out == NULL) {
        fprintf(stderr, "parsed packet output is null\n");
        return -1;
    }

    const unsigned char *bytes = (const unsigned char *)buffer;
    struct iphdr ip;

    // print the received packet for debugging
    // for (int i = 0; i < received_len; i++) {
    //     if (i % 8 == 0) printf("\n%04x ", i);
    //     printf(" %02x", (unsigned char)buffer[i]);
    // }
    // printf("\n");

    if (received_len < sizeof ip) {
        fprintf(stderr, "packet is shorter than an IPv4 header\n");
        return -1;
    }
    memcpy(&ip, bytes, sizeof ip);

    size_t ip_header_len = (size_t)ip.ihl * 4;
    if (ip.version != 4 || ip.ihl < 5 || ip_header_len > received_len) {
        fprintf(stderr, "invalid IPv4 header\n");
        return -1;
    }
    printf("%u\n", (unsigned int)ip.protocol);
    if (ip.protocol != IPPROTO_UDP) {
        fprintf(stderr, "packet does not contain UDP\n");
        return -1;
    }

    // parse the IPv4 header
    size_t ip_total_len = ntohs(ip.tot_len);
    if (ip_total_len < ip_header_len + sizeof(struct udphdr) ||
        ip_total_len > received_len) {
        printf("ip_total_len = %d\n", ip_total_len);
        printf("ip_header_len = %d\n", ip_header_len);
        printf("received_len = %d\n", received_len);
        fprintf(stderr, "invalid IPv4 total length\n");
        return -1;
    }

    // parse the UDP header
    struct udphdr udp;
    memcpy(&udp, bytes + ip_header_len, sizeof udp);
    size_t udp_len = ntohs(udp.len);
    if (udp_len < sizeof udp || udp_len != ip_total_len - ip_header_len) {
        fprintf(stderr, "invalid UDP length\n");
        return -1;
    }

    // parse the overlay addresses
    struct in_addr src_addr;
    struct in_addr dst_addr;
    src_addr.s_addr = ip.saddr;
    dst_addr.s_addr = ip.daddr;
    char src[INET_ADDRSTRLEN];
    char dst[INET_ADDRSTRLEN];
    // store addresses as characters
    if (inet_ntop(AF_INET, &src_addr, src, sizeof src) == NULL ||
        inet_ntop(AF_INET, &dst_addr, dst, sizeof dst) == NULL) {
        perror("inet_ntop");
        return -1;
    }

    size_t payload_offset = ip_header_len + sizeof udp;
    size_t payload_len = udp_len - sizeof udp;

    struct parsed result = {
        .ident = ntohs(ip.id),
        .ttl = ip.ttl,
        .source_port = ntohs(udp.source),
        .dest_port = ntohs(udp.dest),
        .payload = bytes + payload_offset,
        .payload_len = payload_len,
    };
    memcpy(result.src, src, strlen(src) + 1);
    memcpy(result.dst, dst, strlen(dst) + 1);

    printf("IPv4 %s -> %s, id %u, ttl %u, protocol %u\n",
           src, dst, (unsigned int)ntohs(ip.id), (unsigned int)ip.ttl,
           (unsigned int)ip.protocol);
    printf("UDP %u -> %u, payload %zu bytes: ",
           (unsigned int)ntohs(udp.source), (unsigned int)ntohs(udp.dest),
           payload_len);
    // if (payload_len > 0) {
    //     fwrite(bytes + payload_offset, 1, payload_len, stdout);
    // }
    putchar('\n');
    *out = result;
    return 0;
}
