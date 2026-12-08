#include "config.h"
#include <stdio.h>


int router_main(struct config *cfg, const char *my_ip) {
    int index = find_router_by_real_ip(cfg, my_ip);
    if (index < 0) {
        fprintf(stderr, "router %s not found in config\n", my_ip);
        return 1;
    }

    int my_id = cfg->routers[index].id;

    // Router-to-router links involving this router
    // for (int i = 0; i < cfg->n_rlinks; i++) {
    //     const struct rlink *link = &cfg->rlinks[i];
    //     if (link->r1 == my_id)
    //         printf("neighbor router id: %d\n", link->r2);
    //     else if (link->r2 == my_id)
    //         printf("neighbor router id: %d\n", link->r1);
    // }

    // // Prefixes and hosts attached to this router
    // for (int i = 0; i < cfg->n_hlinks; i++) {
    //     const struct hlink *link = &cfg->hlinks[i];
    //     if (link->router_id == my_id)
    //         printf("serves %s, host id %d\n",
    //                link->prefix_text, link->host_id);
    // }


    // open connection to associated host (found in config)
    // each router is on a different loopback address, 101, 102, or 103
    int sock = create_cs3516_socket_on("127.0.0.101");
    char buf[1100];
    // wait for one packet with cs3516_recv and keep the number of bytes it returns
    int n = cs3516_recv(sock, buf, sizeof buf);
    if (n < 0) {
        perror("cs3516_recv");
        return 1;
    }
    printf("received %d bytes\n", n);


    // open connections to other hosts
    
    // when a packet is received, do longest prefix matching
    // then, decrease the TTL and send
}