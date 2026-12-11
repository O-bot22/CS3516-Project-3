to build: make all, then on four terminals in their own directories
/router1 ../main ../config.txt 127.0.0.101
/router2 ../main ../config.txt 127.0.0.102
/host2   ../main ../config.txt 127.0.0.105
/host1   ../main ../config.txt 127.0.0.104

test plan:
When host 1 sends the send_body file, the 1000 byte binary file should be sent as a single 
packet of 1028 bytes preceded by a packet that contains the total expected file size. 
Each router should log the two packets in order, with decreasing TTL.
Host 2 should show the first packet coming in that gives the full file length, and then
write the binary file out to "received"

AI acknologment: AI was used to reference basic C functions and single line c code generation and debugging. 

limits: can only handle text and binary files

audit, host_handle_packet, case 3: the function first parses the packet then we check if bytes_left is 0
if so the first packet is used to set bytes_left to in this case 1000
then the program exits 
on the second packet beacuse bytes_left is != 0 we open received.txt then go to the end of the file
we then read the payload of the packet and write it to received.txt then close the file
we then subtract the bytes read in this case 1000 from bytes left and exit