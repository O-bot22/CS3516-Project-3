#include <stdlib.h>
#include <stdio.h>
#include <inttypes.h>
#include "log.h"

int writeLog(long long time,uint16_t src_ip, uint16_t dst_ip, uint16_t ident,char* status_code, char* next_hop){
    FILE* log = fopen("Router_control.txt", "a");
    char str[256];
    if (log == NULL) {
        return -1;
    }
    snprintf(str, sizeof(str), "%lld", time);//starts the string with the time
    size_t len = strlen(log);//13-14 adds a unit16_t to the end of the current string
    snprintf(log + len, sizeof(log) - len, "%" PRIu16, src_ip);
    len = strlen(log);
    snprintf(log + len, sizeof(log) - len, "%" PRIu16, dst_ip);
    len = strlen(log);
    snprintf(log + len, sizeof(log) - len, "%" PRIu16, ident);
    strcat(log,status_code);
    strcat(log,next_hop);
    fprintf(log, "%s",str);
    fclose(log);
    return 0;
}