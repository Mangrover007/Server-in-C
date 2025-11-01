#include "Server.cpp"

int main() {

    Server server = Server();
    server.list(3000);
    
    while (1) {
        server.frame();
    }

    return 0;
}
