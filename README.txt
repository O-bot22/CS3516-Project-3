to build: make all, then on four terminals run 
./main config.txt 127.0.0.101
./main config.txt 127.0.0.102
./main config.txt 127.0.0.105 
cd host1 && ../main ../config.txt 127.0.0.104 (run last)

expected log: out puts the role and then when they send or recive output
they print the recived bytes to terminal, when sending they print the bytes
sent when reciving they print the packet header then the ttl funct

AI acknologment: we used ai for starting the server and client code.

limits: router handle packet can only go to "127.0.0.105"