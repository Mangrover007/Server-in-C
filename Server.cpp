#include "Server.hpp"

// helper functions
bool ends_with(const std::string &str, const std::string &suffix) {
    if (suffix.size() > str.size()) return false;
    return std::equal(suffix.rbegin(), suffix.rend(), str.rbegin());
}

std::string get_mime_type(std::string path) {
    if (ends_with(path, ".html")) return "text/html";
    if (ends_with(path, ".css")) return "text/css";
    return "text/plain";
}

Server::Server(int port) {
    FD_ZERO(&masterfds);
    time = {
        .tv_sec = 0,
        .tv_usec = 10000
    };
    addr = {
        .sin_family = AF_INET,
        .sin_port = htons(port),
        .sin_addr = INADDR_ANY
    };
}

Server::~Server() {
    clos();
}

void Server::list(int nonBlocking) {
    listeningSocketfd = socket(AF_INET, SOCK_STREAM, 0);

    // make port reusable because im sick of waiting 1 min after restart
    int reuse = 1;
    setsockopt(listeningSocketfd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

    bind(listeningSocketfd, (sockaddr *)&addr, sizeof(addr));
    listen(listeningSocketfd, _BACKLOG);
    ioctl(listeningSocketfd, FIONBIO, &nonBlocking);
    FD_SET(listeningSocketfd, &masterfds);
    maxReadfd = listeningSocketfd;
}

void Server::clos() {
    if (listeningSocketfd > 0) close(listeningSocketfd);
    for (int fd : clientfd_set) close(fd);
    clientfd_set.clear();
    FD_ZERO(&masterfds);
}

void Server::frame() {
    fd_set readfds = masterfds;
    int ready_readfds = select(maxReadfd + 1, &readfds, nullptr, nullptr, &time);
    if (ready_readfds <= 0) return;

    if (FD_ISSET(listeningSocketfd, &readfds)) {
        int clientfd = accept(listeningSocketfd, nullptr, nullptr);
        if (clientfd >= 0) {
            FD_SET(clientfd, &masterfds);
            clientfd_set.push_back(clientfd);
            maxReadfd = std::max(maxReadfd, clientfd);
        }
    }

    // check for read ready client fds
    for (int client_fd : clientfd_set) {
        if (FD_ISSET(client_fd, &readfds)) {
            std::string recbuf;
            recbuf.resize(20 * 1024);
            int recbytes = recv(client_fd, &recbuf[0], recbuf.size(), 0);
            if (recbytes > 0) {
                recbuf.resize(recbytes);
                // std::cout << recbuf << '\n';

                // preprocess request
                std::string req_type = recbuf.substr(0, recbuf.find(' ', 0));
                
                if (req_type == "GET") {
                    std::string req_file = _DIR + recbuf.substr(4, recbuf.find(' ', 4) - 4);
                    
                    // send response
                    int filefd = open(req_file.c_str(), O_RDONLY);
                    if (filefd > 0) {
                        // send headers
                        std::string header = 
                            "HTTP/1.1 200 OK\r\n"
                            "Content-Type: " + get_mime_type(req_file) + "\r\n"
                            "Connection: close\r\n"
                            "\r\n";
                        send(client_fd, header.c_str(), header.size(), 0);

                        // send file
                        struct stat stats;
                        stat(req_file.c_str(), &stats); // dump
                        sendfile(client_fd, filefd, 0, stats.st_size);
                    }
                    else {
                        // std::cout << "file not open - " << req_file << '\n';
                        std::string header = 
                            "HTTP/1.1 404 Not Found\r\n"
                            "Connection: close\r\n"
                            "\r\n";
                        send(client_fd, header.c_str(), header.size(), 0);
                    }
                }
                else {
                    std::string header = 
                        "HTTP/1.1 501 Not Implemented\r\n"
                        "Connection: close\r\n"
                        "\r\n";
                    send(client_fd, header.c_str(), header.size(), 0);
                }
            }
            close (client_fd);
            FD_CLR(client_fd, &masterfds);
        }
    }
}
