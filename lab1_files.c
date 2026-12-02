/* Lab 1: read send_body in 1000-byte chunks and append each chunk to "received".
 * Predict first: for a 2500-byte file, how many packets? How big is the last one?
 * Man pages: man 3 fopen, man 3 fseek, man 3 ftell, man 3 fread, man 3 fwrite
 */
#include <stdio.h>
#define MAXPAYLOAD 1000

int main(void) {
    FILE *in = fopen("send_body", "rb");
    if (!in) { perror("send_body"); return 1; }

    /* TODO 1: find the size of the file. Jump to the end with fseek, read the
     *         position with ftell, then go back to the start with rewind. */
    long size = 0;
    fseek(in, 0, SEEK_END); // puts us at the end of the file
    size = ftell(in); // report how many bytes we moved
    rewind(in);

    /* TODO 2: open "received" so that bytes are APPENDED and treated as binary.
     *         Which fopen mode does that? */
    FILE *out = fopen("received.txt", "ab");
    if (!out) { perror("received"); return 1; }

    unsigned char buf[MAXPAYLOAD];
    size_t n;
    int packets = 0;
    /* TODO 3: loop: read up to MAXPAYLOAD bytes with fread (what does it return?),
     *         write exactly the bytes you read to out with fwrite, count the packet.
     *         Stop when fread returns 0. */
    (void)buf; (void)n; (void)in;
    while((n = fread(buf, 1, MAXPAYLOAD, in)) > 0){ 
        fwrite(buf, 1, n, out);       
        packets++;
    }

    printf("file size %ld bytes, %d packets\n", size, packets);
    fclose(in);
    fclose(out);
    return 0;
}
