#ifndef SERVER_HPP
#define SERVER_HPP

#include <iostream>
#include <string>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <poll.h>
#include <vector>
#include <map>
#define PORT "6667"
#include "Channel.hpp"
#include "Client.hpp"
#include "utils.hpp"

#define RPL_WELCOME 001
#define RPL_YOURHOST 002
#define RPL_CREATED 003
#define RPL_MYINFO 004
#define RPL_WHOISUSER 311
#define RPL_WHOISSERVER 312
#define RPL_ENDOFWHOIS 318

typedef struct Message
{
    char *prefix;
    char *command;
    char **params;

    ~Message()
    {
        free(prefix);
        free(command);
        if (params)
        {
            for (int i = 0; params[i]; i++)
                free(params[i]);
            free(params);
        }
    }
} Message;

class Server
{
    public :
        Server();
        ~Server();

        const char *inet_ntop2(void *addr, char *buf, size_t size);
        int         get_listener_socket(void);

        void add_to_pfds(struct pollfd **pfds, int newfd, int *fd_count, int *fd_size);
        void del_from_pfds(struct pollfd pfds[], int i, int *fd_count);

        void handle_new_connection(int listener, int *fd_count, int *fd_size, struct pollfd **pfds);
        void get_new_client_data(Client *client);
        void handle_client_data(int listener, int *fd_count, struct pollfd *pfds, int *pfd_i);
        void process_connections(int listener, int *fd_count, int *fd_size, struct pollfd **pfds);
        

        void    cmdPass(Client *client, char **params);
        void    cmdNick(Client *client, char **params);
        void    cmdUser(Client *client, char **params);
        void    cmdCap(Client *client, char **params);
        void    cmdPing(Client *client, char **params);
        void    cmdPong(Client *client, char **params);
        void    cmdPrivMsg(Client *client, char **params);

        void    sendWelcome(Client *client);
        void    removeClient(Client *client);
        void    cmdJoin(Client *client, char **params);

        int listener;
        int fd_size;
        int fd_count;

        struct pollfd *pfds;
        std::vector<Client *> clients;
        std::map<std::string, void(Server::*)(Client *, char **)> _commands;
        std::vector<Channel *> channel_list;

    private :
        std::string _name;
        std::string _server_password;
};

std::vector<Message *> parseMessage(char *in_msg);
bool is_digit(const char *av);
bool nickname_in_list(const std::string nickname, std::vector<Client *> clients);
bool existing_channel(const std::string name, std::vector<Channel *> channel_list);

#endif