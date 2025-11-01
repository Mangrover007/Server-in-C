#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <unistd.h>
#include <vector>
#include <string>
#include <iostream>
#include <algorithm>
#include <fcntl.h>
#include <string.h>
#include <sys/sendfile.h>
#include <sys/stat.h>

#define _DIR "/home/mangrover/Desktop/Test"
#define _BACKLOG 10

class Server {
private:
    int listeningSocketfd;
    struct sockaddr_in addr;

    fd_set masterfds;
    timeval time;
    int maxReadfd;

    std::vector<int> clientfd_set;

public:
    Server(int port = 3000);
    ~Server();

    void list(int nonBlocking = 1);
    void clos();
    void frame();
};

