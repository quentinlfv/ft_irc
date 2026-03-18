#include "Server.hpp"

static bool &get_running()
{
    static bool running = true;
    return running;
}

void sig_handler(int sig)
{
    (void)sig;
    get_running() = false;
}

int main(void)
{
    signal(SIGINT, sig_handler);
    Server serv;

    while (get_running()) {
        int poll_count = poll(serv.pfds, serv.fd_count, -1);

        if (poll_count == -1) {
            perror("poll");
            break;
        }

        // Run through connections looking for data to read
        serv.process_connections(serv.listener, &serv.fd_count, &serv.fd_size, &serv.pfds);
    }
}