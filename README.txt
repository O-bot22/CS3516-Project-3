to build: make all, then on four trminals in their own directories
/router1 ../main ../config.txt 127.0.0.101
../main ../config.txt 127.0.0.102
/host2 ../main ../config.txt 127.0.0.105
/host1 ../main ../config.txt 127.0.0.104 

test plan:
we run a basic text file which has each instance output the bytes and the size of the payload that passes through
then we check if recived.txt has the correct data
then we run a binary file with random charecters which dose the same process

AI acknologment: we used ai for starting the server and client code. 

limits: can only handle text and binary files

audit, host_handle_packet, case 3: the function first parses the packet then we check if bytes_left is 0
if so the first packet is used to set bytes_left to in this case 1000
then the program exits 
on the second packet beacuse bytes_left is != 0 we open recived.txt then go to the end of the file
we then read the payload of the packet and write it to recived.txt then close the file
we then subtract the bytes read in this case 1000 from bytes left and exit