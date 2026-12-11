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
#define MAXPAYLOAD 1000        /*only have a payload of up to 1000 bytes*/

int files_recv = 0;//how many files a host has recived
size_t bytes_left = 0;

static volatile sig_atomic_t stop = 0;
static void on_sigint(int s) { (void)s; stop = 1; }

size_t find_bytes(char* file){
    FILE *fp = fopen(file, "rb");
    if (fp == NULL) {
        perror("Failed to open file");
        return 1;
    }

    // 1. Determine the file size
    fseek(fp, 0, SEEK_END);
    long file_size = ftell(fp);
    rewind(fp); // Move file pointer back to the start

    // 2. Allocate memory for the bytes
    unsigned char *buffer = malloc(file_size);
    if (buffer == NULL) {
        perror("Memory allocation failed");
        fclose(fp);
        return 1;
    }

    // 3. Read all bytes into the buffer
    size_t bytes_read = fread(buffer, 1, file_size, fp);
    return bytes_read;
}


/* ---------- TODO 1 : host sends a file ----------
 * Called once, before the loop, on a host that has send_config.txt.
 * Read send_config.txt, send the file size, then the file in 1,000-byte chunks. */
static void host_send_file(const struct config *cfg, int me, int sock, char router_ip[16]) {
    FILE* config_file = fopen("send_config.txt","r");
    char ip[17];
    fscanf(config_file,"%s",ip);
    uint16_t sport;
    fscanf(config_file, "%" SCNu16, &sport);
    uint16_t dport;
    fscanf(config_file, "%" SCNu16, &dport);
    printf("enter file to send\n");
    char file[256]; // = "send_body.txt";
    char buf[1028];
    scanf("%s",file);
    size_t bytes = find_bytes(file);
    int packets = (int)(bytes / MAXPAYLOAD + (bytes % MAXPAYLOAD != 0));
    FILE *in = fopen(file, "rb");
    // use lab2 to build the header
    unsigned char pkts[packets][1028];
    int packet_lengths[packets];
    // use the overlay addressess
    int len;
    for (int i = 0; i<packets; i++){
        int n = fread(buf, 1, MAXPAYLOAD, in);
        printf("N bytes read: %d", n);
        // skip the first ident since it is for the file size
        len = build_packet(pkts[i], cfg->hosts[me].overlay_ip, ip, i + 1, 10, sport, dport, buf, n);
        packet_lengths[i] = n;
        for (int j = 0; j < len; j++) {
            if (j % 8 == 0) printf("\n%04x ", j);
            printf(" %02x", (unsigned char)pkts[j]);
        }

    }
    fclose(in);
    printf("\n");
    
    // send packets from our address
    // each router is on a different loopback address, 101, 102, or 103
    // int sock = create_cs3516_socket_on("127.0.0.101");

    // char msg[] = "HELLO";
    // send message to our router
    int n = 0;
    unsigned char size[1028];
    char str[21];
    snprintf(str, sizeof(str), "%zu", bytes);
    printf("number of bytes we will need to send: %d\n", bytes);
    printf("Size in string form: %s\n", str);
    printf("size of the size string: %d\n", sizeof(str));
    build_packet(size, cfg->hosts[me].overlay_ip, ip, 0, 10, sport, dport, str, (int)strlen(str));
    cs3516_send(sock, (char *)size, len, inet_addr(router_ip));
    for (int i = 0; i<packets; i++){
        n = cs3516_send(sock, pkts[i], packet_lengths[i] + 28, inet_addr(router_ip));
        sleep(0.01);
    }

    if (n < 0) {
        perror("cs3516_send");
        return 1;
    }
    printf("sent %d bytes\n", bytes);
}

/* ---------- TODO 2 : host receives a packet ----------
 * Called for every packet that arrives at a host. Append the data to "received".
 * Keep the counts you need for received_stats.txt. */
static void host_handle_packet(const struct config *cfg, int me, char *buf, int n) {
    struct parsed packet;
    FILE* stats = fopen("recived_stats.txt","ab");
    if (parse_packet(buf, n, &packet) != 0){
        printf("parsing failed\n");
        return; // parsing failed
    }
    fprintf(stats,"overlay ip: %s source port: %" PRIu16 " destination port: %" PRIu16 "\n",packet.dst,packet.dest_port,packet.source_port);

    if(bytes_left == 0){
        files_recv++;
        bytes_left = (size_t)strtoull(packet.payload, NULL, 10);
        printf("bytes left: %d\n", bytes_left);
    }
    else{
        char file_name[50];
        printf("host_handle_packet: TODO (got %d bytes)\n", packet.payload_len);
        FILE* in_file = fopen("recived","ab");
        char buffer[BUF_SIZE];
        fseek(in_file, 0, SEEK_END);
        fwrite(packet.payload,1, packet.payload_len,in_file);
        fclose(in_file);
        bytes_left -= packet.payload_len;
    }
}

/* ---------- TODO 3 : router forwards a packet ----------
 * Called for every packet that arrives at a router. Steps, in order:
 *   subtract 1 from the TTL; if it is 0, log TTL_EXPIRED and stop;
 *   look up the destination; if there is no match, log NO_ROUTE_TO_HOST and stop;
 *   otherwise log SENT_OKAY with the next hop and send it. */
static void router_handle_packet(const struct config *cfg, int me, int sock, char *buf, int n, struct hlink routing_table[256], int n_entries) {    
    if (n < 0) {
        perror("cs3516_recv");
        return 1;
    }

    // print bytes for debugging
    // for (int i = 0; i < n; i++) {
    //     if (i % 8 == 0) printf("\n%04x ", i);
    //     printf(" %02x", (unsigned char)buf[i]);
    // }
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
    const char *next_hop_ip = "000.000.000.000";

    // 1. If it is a host we know, send it there
    // for (int i = 0; i < n_hosts; i++){
    //     if(cfg->hosts[find_host_by_real_ip()] known_hosts[i])
    // }

    // 2. If we do not know the host, look for the best router that does
    // dest-overlay -> prefix -> router # -> router ip
    int best_rule = -1;
    int best_router = -1;
    for (int i = 0; i < n_entries; i++){
        // check if prefix matches
        // (ip & mask) == (prefix & mask)
        printf("Checking addr %s with prefix %s\n", packet.dst, routing_table[i].prefix_text);
        uint32_t mask = routing_table[i].prefix_len == 0 ? 0u : UINT32_MAX << (32 - routing_table[i].prefix_len);
        if ((ntohl(inet_addr(packet.dst)) & mask) == (routing_table[i].prefix_net & mask)){
            // check if prefix is better
            if(routing_table[i].prefix_len > best_rule){
                // set new best rule, and set new IP
                best_rule = routing_table[i].prefix_len;
                best_router = routing_table[i].router_id;
                printf("new best router: %d\n", best_router);
            }
        }
    }

    // get ip from router #
    if(best_rule >= 0 && best_router >= 0){
        printf("me is router: %d\n", cfg->routers[me].id);
        if(best_router == cfg->routers[me].id){
            printf("looking for host...\n");
            // find real ip of the host
            for(int i=0; i < cfg->n_hosts; i++){
                if(strcmp(cfg->hosts[i].overlay_ip, packet.dst) == 0){
                    next_hop_ip = cfg->hosts[i].real_ip;
                    printf("matched the ip to the host: %s\n", next_hop_ip);
                }
            }
        }else{
            // find real ip of next router
            for(int i=0; i < cfg->n_routers; i++){
                if(cfg->routers[i].id == best_router){
                    next_hop_ip = cfg->routers[i].real_ip;
                    printf("matched the ip to the best: %s\n", next_hop_ip);
                }
            }
        }
    }else{
        printf("No next hop found\n");
        return;
    }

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
    print_config(&cfg);

    int r = find_router_by_real_ip(&cfg, argv[2]);
    int h = find_host_by_real_ip(&cfg, argv[2]);
    if (r < 0 && h < 0) { fprintf(stderr, "%s is not in the configuration\n", argv[2]); return 1; }
    int is_router = (r >= 0);
    int me = is_router ? r : h;
    printf("I am %s %d (%s)\n", is_router ? "router" : "host",
           is_router ? cfg.routers[r].id : cfg.hosts[h].id, argv[2]);

    // fill out the routing table if we are a router
    // support up to 10 routers
    int routers[10] = {};
    int links = 0;
    struct hlink routing_table[256] = {};
    int n_entries = 0;

    char router_ip[16] = {};

    if(is_router){
        // print_config(&cfg);
        // record links we have to other routers
        for (int i = 0; i < cfg.n_rlinks; i++) {
            // if we are the first one of the link
            if(cfg.rlinks[i].r1 == cfg.routers[r].id){
                // add the router id to the table
                routers[links] = cfg.rlinks[i].r2;
                // goes by int of router
                links++;
            }else if (cfg.rlinks[i].r2 == cfg.routers[r].id){
                // add the router id to the table
                routers[links] = cfg.rlinks[i].r1;
                links++;
            }
        }
        // if any of the router rules involve the links we just added, add it to the table
        for (int i=0; i < cfg.n_hlinks; i++){
            // for every route, add only the ones connected to routers we know
            // printf("another rule\n");
            for (int l=0; l < links; l++){
                // printf("another dolla\n");
                // add hosts that all the routers we are connected to know, or hosts attached to us
                if(routers[l] == cfg.hlinks[i].router_id || cfg.routers[r].id == cfg.hlinks[i].router_id){
                    // printf("hit\n");
                    // add that rule to that router #
                    routing_table[n_entries] = cfg.hlinks[i];
                    n_entries++;
                    // stop checking other routes since we know we added this rule already
                    break;
                }else{
                    // printf("Router not matched: %d\n", cfg.hlinks[i].router_id);
                    // printf("me: %d\n", cfg.routers[r].id);

                    // printf("I am %s %d (%s)\n", is_router ? "router" : "host",
                    //     is_router ? cfg.routers[r].id : cfg.hosts[h].id, argv[2]);
                }
            }
            // if the prefix is for us
            // if(cfg.routers[r].id == cfg.hlinks[i].router_id){
            //     // add any known hosts on that prefix
            //     for(int h=0; h < cfg.n_hosts; h++){
            //         known_hosts[n_hosts] = cfg.hlinks[i].;
            //         n_hosts++;
            //         // routing_table[n_entries] = {                                                /* type 4 */
            //         //     -1, 0, // not a router, and no delay
            //         //     d;     /* prefix, host byte order (e.g. 1.2.3.0 = 0x01020300) */
            //         //     32,          /* the number after the slash */
            //         //     "0.0.0.0/24",    /* "1.2.3.0/24", for printing */
            //         //     int host_id, 0
            //         // };
            //     }
            // }
        }
        printf("\nparsed rules...\n");
        for (int i = 0; i < n_entries; i++) {
            printf("prefix %s via router %d -> host %d\n", routing_table[i].prefix_text, routing_table[i].router_id,
               routing_table[i].host_id);
        }
    } else {
        // find which router to forward packets to
        for (int i = 0; i < cfg.n_hlinks; i++){
            // if the link to a router names us
            if(cfg.hlinks[i].host_id == cfg.hosts[h].id){
                // store the router the link describes as who we should send packets to
                snprintf(router_ip, sizeof router_ip, "%s",
                     cfg.routers[find_router_by_id(&cfg, cfg.hlinks[i].router_id)].real_ip);
            }
        }
    }

    int sock = create_cs3516_socket_on(argv[2]);
    signal(SIGINT, on_sigint);
    if (!is_router && access("send_config.txt", F_OK) == 0)
        host_send_file(&cfg, me, sock, router_ip);

    char buf[BUF_SIZE];
    struct pollfd p = { .fd = sock, .events = POLLIN, .revents = 0 };
    while (!stop) {
        int ready = poll(&p, 1, POLL_MS);
        if (ready > 0 && (p.revents & POLLIN)) {
            int n = cs3516_recv(sock, buf, sizeof buf);
            if (n < 0) { perror("recv"); continue; }
            if (is_router) router_handle_packet(&cfg, me, sock, buf, n, routing_table, n_entries);
            else           host_handle_packet(&cfg, me, buf, n);
        }
    }

    if (!is_router) host_finish(&cfg, me);
    close(sock);
    return 0;
}