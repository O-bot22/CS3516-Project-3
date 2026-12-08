#include <stdlib.h>
#include <stdio.h>
#include <inttypes.h>
#include "log.h"

int writeLog(long long time,const char * src_ip, const char * dst_ip, uint16_t ident,char* status_code, char* next_hop){
    FILE* log = fopen("Router_control.txt", "a");
    char str[256];
    if (log == NULL) {
        return -1;
    }
    snprintf(str, sizeof(str), "%lld", time);//starts the string with the time
    strcat(str, " ");
    size_t len = strlen(str);//13-14 adds a unit16_t to the end of the current string
    strcat(str, src_ip);
    // snprintf(str + len, sizeof(str) - len, "%" PRIu16, src_ip);
    strcat(str, " ");
    len = strlen(str);
    // snprintf(str + len, sizeof(str) - len, "%" PRIu16, dst_ip);
    strcat(str, dst_ip);
    strcat(str, " ");
    len = strlen(str);
    snprintf(str + len, sizeof(str) - len, "%" PRIu16, ident);
    strcat(str, " ");
    strcat(str,status_code);
    strcat(str, " ");
    strcat(str,next_hop);
    fprintf(log, "%s\n",str);
    fclose(log);
    return 0;
}