/* main.c: starter for the overlay node (router or host). Single threaded.
 *
 * Run:  ./filename config.txt MY_REAL_IP
 *
 * main() does the following:
 *   1. reads the config,
 *   2. works out whether this program is a router or a host from MY_REAL_IP,
 *   3. binds one UDP socket to that address,
 *   4. runs one poll() loop that hands each arriving packet to your code.
 *
 */

#include <stdio.h>
#include <string.h>
#include <signal.h>
#include <poll.h>
#include <time.h>
#include <unistd.h>
#include "config.h"
#include "config.c"
#include "packet.c"
#include "log.h"
#include "log.c"
#include "cs3516sock_patched.h"

#include <stdint.h>
#include <arpa/inet.h>
#include <netinet/ip.h>
#include <netinet/udp.h>

#define BUF_SIZE 1100          /* the largest overlay packet is 1,028 bytes */
#define POLL_MS  1000          /* wake up every second so we never block forever */

static volatile sig_atomic_t stop = 0;
static void on_sigint(int s) { (void)s; stop = 1; }


/* ---------- TODO 1 : host sends a file ----------
 * Called once, before the loop, on a host that has send_config.txt.
 * Read send_config.txt, send the file size, then the file in 1,000-byte chunks. */
static void host_send_file(const struct config *cfg, int me, int sock) {
    printf("host_send_file: TODO\n");

    // use lab2 to build the header
    unsigned char pkt[1028];
    // use the overlay addressess
    int len = build_packet(pkt, cfg->hosts[me].overlay_ip, "10.1.0.2", 3, 2, 5000, 6000, "HELLO", 5);
    for (int i = 0; i < len; i++) {
        if (i % 8 == 0) printf("\n%04x ", i);
        printf(" %02x", (unsigned char)pkt[i]);
    }
    printf("\n");
    
    // send packets from our address
    // each router is on a different loopback address, 101, 102, or 103
    // int sock = create_cs3516_socket_on("127.0.0.101");

    // char msg[] = "HELLO";
    // send message to our router
    int n = cs3516_send(sock, pkt, len, inet_addr("127.0.0.101"));

    if (n < 0) {
        perror("cs3516_send");
        return 1;
    }
    printf("sent %d bytes\n", n);
}

/* ---------- TODO 2 : host receives a packet ----------
 * Called for every packet that arrives at a host. Append the data to "received".
 * Keep the counts you need for received_stats.txt. */
static void host_handle_packet(const struct config *cfg, int me, char *buf, int n) {
    (void)cfg; 
    (void)me; 
    (void)buf;
    printf("host_handle_packet: TODO (got %d bytes)\n", n);
}

/* ---------- TODO 3 : router forwards a packet ----------
 * Called for every packet that arrives at a router. Steps, in order:
 *   subtract 1 from the TTL; if it is 0, log TTL_EXPIRED and stop;
 *   look up the destination; if there is no match, log NO_ROUTE_TO_HOST and stop;
 *   otherwise log SENT_OKAY with the next hop and send it. */
static void router_handle_packet(const struct config *cfg, int me, int sock, char *buf, int n) {
    (void)cfg; 
    (void)me; 
    (void)sock; 
    (void)buf;
    
    if (n < 0) {
        perror("cs3516_recv");
        return 1;
    }

    // print bytes for debugging
    for (int i = 0; i < n; i++) {
        if (i % 8 == 0) printf("\n%04x ", i);
        printf(" %02x", (unsigned char)buf[i]);
    }
    printf("\n");
    printf("received %d bytes\n", n);
    printf("router_handle_packet: TODO (got %d bytes)\n", n);

    // remove 1 from TTL
    struct parsed packet;
    if (parse_packet(buf, n, &packet) != 0){
        printf("parsing failed\n");
        return; // parsing failed
    }
    printf("checking ttl...\n");
    if(packet.ttl <= 1){
        int n = writeLog(time(NULL),packet.src,packet.dst,packet.ident,"TTL_EXPIRED","0");
        printf("%d\n", n);
        return;
    }
    // create a new packet so that all functions are clean
    build_packet(buf, packet.src, packet.dst, packet.ident, packet.ttl - 1, packet.source_port, packet.dest_port, packet.payload, packet.payload_len);

    // TODO: look up where to send next based on desination
    const char *next_hop_ip = "127.0.0.105"; // use a second host for now

    // send to next hop
    int bytes_sent = cs3516_send(sock, buf, n, inet_addr(next_hop_ip));

    if (bytes_sent < 0) {
        perror("cs3516_send");
        return 1;
    }
    printf("routed %d bytes\n", bytes_sent);
    return 0;
}

/* ---------- TODO 4 : write received_stats.txt ----------
 * Called once when the program stops (press Ctrl-C). Hosts only. */
static void host_finish(const struct config *cfg, int me) {
    (void)cfg; 
    (void)me;
    printf("host_finish: TODO\n");
}

int main(int argc, char **argv) {
    if (argc != 3) { fprintf(stderr, "usage: %s config.txt MY_REAL_IP\n", argv[0]); return 1; }

    struct config cfg;
    if (parse_config(argv[1], &cfg) != 0) return 1;

    int r = find_router_by_real_ip(&cfg, argv[2]);
    int h = find_host_by_real_ip(&cfg, argv[2]);
    if (r < 0 && h < 0) { fprintf(stderr, "%s is not in the configuration\n", argv[2]); return 1; }
    int is_router = (r >= 0);
    int me = is_router ? r : h;
    printf("I am %s %d (%s)\n", is_router ? "router" : "host",
           is_router ? cfg.routers[r].id : cfg.hosts[h].id, argv[2]);

    int sock = create_cs3516_socket_on(argv[2]);
    signal(SIGINT, on_sigint);

    if (!is_router && access("send_config.txt", F_OK) == 0)
        host_send_file(&cfg, me, sock);

    char buf[BUF_SIZE];
    struct pollfd p = { .fd = sock, .events = POLLIN, .revents = 0 };
    while (!stop) {
        int ready = poll(&p, 1, POLL_MS);
        if (ready > 0 && (p.revents & POLLIN)) {
            int n = cs3516_recv(sock, buf, sizeof buf);
            if (n < 0) { perror("recv"); continue; }
            if (is_router) router_handle_packet(&cfg, me, sock, buf, n);
            else           host_handle_packet(&cfg, me, buf, n);
        }
    }

    if (!is_router) host_finish(&cfg, me);
    close(sock);
    return 0;
}