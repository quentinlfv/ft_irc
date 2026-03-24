#include "Server.hpp"

Server::Server(): _name("ircserver"), _server_password("password") {

   _commands["PASS"] = &Server::cmdPass;
   _commands["NICK"] = &Server::cmdNick;
   _commands["USER"] = &Server::cmdUser;
   _commands["CAP"] = &Server::cmdCap;
   _commands["PING"] = &Server::cmdPing;
   _commands["PONG"] = &Server::cmdPong;
   _commands["PRIVMSG"] = &Server::cmdPrivMsg;
   _commands["WHOIS"] = &Server::cmdWhoIs;
   _commands["JOIN"] = &Server::cmdJoin;

    fd_size = 5;
    fd_count = 0;
    pfds = (pollfd *)malloc(sizeof *pfds * fd_size);

    // Set up and get a listening socket
    listener = get_listener_socket();

    if (listener == -1) {
        fprintf(stderr, "error getting listening socket\n");
        exit(1);
    }

    // Add the listener to set;
    // Report ready to read on incoming connection
    pfds[0].fd = listener;
    pfds[0].events = POLLIN;

    fd_count = 1; // For the listener

    puts("pollserver: waiting for connections...");
}

Server::~Server() {
    size_t i = 0;
    while (i < clients.size())
        delete clients[i++];
    i = 0;
    while (i < channel_list.size())
        delete channel_list[i++];
    free(pfds);
}

const char *Server::inet_ntop2(void *addr, char *buf, size_t size)
{
    struct sockaddr_storage *sas = (sockaddr_storage *)addr;
    struct sockaddr_in *sa4;
    struct sockaddr_in6 *sa6;
    void *src;
    switch (sas->ss_family) {
        case AF_INET:
            sa4 = (sockaddr_in *)addr;
            src = &(sa4->sin_addr);
            break;
        case AF_INET6:
            sa6 = (sockaddr_in6 *)addr;
            src = &(sa6->sin6_addr);
            break;
        default:
            return NULL;
    }
    return inet_ntop(sas->ss_family, src, buf, size);
}
/*
tps://beej.us/guide/bgnet/source/examples/pollserver.c
pter 7. Slightly Advanced Techniques 45
 * Return a listening socket.
 */
int Server::get_listener_socket(void)
{
    int listener; // Listening socket descriptor
    int yes=1; // For setsockopt() SO_REUSEADDR, below
    int rv;
    struct addrinfo hints, *ai, *p;
    // Get us a socket and bind it
    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;
    if ((rv = getaddrinfo(NULL, PORT, &hints, &ai)) != 0) {
        fprintf(stderr, "pollserver: %s\n", gai_strerror(rv));
        exit(1);
    }
    for(p = ai; p != NULL; p = p->ai_next) {
        listener = socket(p->ai_family, p->ai_socktype,
                p->ai_protocol);
        if (listener < 0) {
            continue;
        }
        // Lose the pesky "address already in use" error message
        setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &yes,
                sizeof(int));
        if (bind(listener, p->ai_addr, p->ai_addrlen) < 0) {
            close(listener);
            continue;
        }
        break;
    }
    // If we got here, it means we didn't get bound
    if (p == NULL) {
        return -1;
    }
    freeaddrinfo(ai); // All done with this
                      // Listen
    if (listen(listener, 10) == -1) {
        return -1;
    }
    return listener;
}
/*
 * Add a new file descriptor to the set.
 */
void Server::add_to_pfds(struct pollfd **pfds, int newfd, int *fd_count,
        int *fd_size)
{
    // If we don't have room, add more space in the pfds array
    if (*fd_count == *fd_size) {
        *fd_size *= 2; // Double it
        *pfds = (pollfd *)realloc(*pfds, sizeof(**pfds) * (*fd_size));
    }

    (*pfds)[*fd_count].fd = newfd;
    (*pfds)[*fd_count].events = POLLIN; // Check ready-to-read
    (*pfds)[*fd_count].revents = 0;

    (*fd_count)++;
}

/*
 * Remove a file descriptor at a given index from the set.
 */
void Server::del_from_pfds(struct pollfd pfds[], int i, int *fd_count)
{
    // Copy the one from the end over this one  
    pfds[i] = pfds[*fd_count-1];

    (*fd_count)--;
}

/*
 * Handle incoming connections.
 */
void Server::handle_new_connection(int listener, int *fd_count,
        int *fd_size, struct pollfd **pfds)
{
    struct sockaddr_storage remoteaddr; // Client address
    socklen_t addrlen;
    int newfd; // Newly accept()ed socket descriptor
    char remoteIP[INET6_ADDRSTRLEN];
    Client *new_client;

    addrlen = sizeof(remoteaddr);
    newfd = accept(listener, (struct sockaddr *)&remoteaddr,
            &addrlen);

    if (newfd == -1) {
        perror("accept");
    } else {
        add_to_pfds(pfds, newfd, fd_count, fd_size);

        new_client = new(Client);
        new_client->setFd(newfd);
        clients.push_back(new_client);

        printf("pollserver: new connection from %s on socket %d\n",
                inet_ntop2(&remoteaddr, remoteIP, sizeof remoteIP),
                newfd);
    }
}

/*
 * Handle regular client data or client hangups.
 */
void Server::handle_client_data(int listener, int *fd_count,
        struct pollfd *pfds, int *pfd_i)
{
    char buf[256]; // Buffer for client data

    int nbytes = recv(pfds[*pfd_i].fd, buf, sizeof buf, 0);

    int sender_fd = pfds[*pfd_i].fd;

    Client *sender_client;

    for (size_t i = 0; i < clients.size(); i++) {
        if (clients[i]->getFd() == sender_fd) {
            sender_client = clients[i];
            break;
        }
    }

    if (nbytes <= 0) { // Got error or connection closed by client
        if (nbytes == 0) {
            // Connection closed
            printf("pollserver: socket %d hung up\n", sender_fd);
        } else {
            perror("recv");
        }

        close(pfds[*pfd_i].fd); // Bye!

        del_from_pfds(pfds, *pfd_i, fd_count);

        removeClient(sender_client);
        std::cout << "clients.size() = " << clients.size() << std::endl;

        // reexamine the slot we just deleted
        (*pfd_i)--;

    } else { // We got some good data from a client

        // add terminating bytes because recv() dont add it
        buf[nbytes] = '\0';

        // parse message into struct Message
        sender_client->appendBuffer(std::string(buf, nbytes));
        std::string buffer = sender_client->getBuffer();
        sender_client->clearBuffer();
        std::vector<Message> parsed_msg = parseMessage(buffer);
        sender_client->appendBuffer(buffer); // keep incomplete leftover for next recv
        
        // for (size_t i = 0; i < parsed_msg_str.size(); i++) {
        //     std::cout << "command " << i << " > " << parsed_msg_str[i].command << std::endl;
        // for (int j = 0; parsed_msg[i]->params[j] != NULL; j++) {
        //         std::cout << "params " << j << " > " << parsed_msg_str[i].params[j] << std::endl;
        //     }
        // }
        
        


        //call CMD function
        for (size_t i = 0; i < parsed_msg.size(); i++) {

            std::map<std::string, void(Server::*)(Client *, std::vector<std::string>)>::iterator it_cmd = _commands.find(parsed_msg[i].command);
            if (it_cmd != _commands.end()) {
                        (this->*(it_cmd->second))(sender_client, parsed_msg[i].params);
            }
            else {
                std::vector<std::string> tmp;
                tmp.push_back(parsed_msg[i].command);
                sendReplyFromServer(sender_client, ERR_UNKNOWNCOMMAND, tmp, "Unknown command");
                
            }
        }

        // printf("%d | %d | %d\n", sender_client->getStatePass(), sender_client->getStateHasNick(), sender_client->getStateHasUser());
        
        //Set registered and send Welcome message
        if (!sender_client->getStateRegister() && sender_client->getStateHasNick()
                    && sender_client->getStateHasUser() && sender_client->getStatePass()) {
            sender_client->setStateRegister(true);
            sendReplyFromServer(sender_client, RPL_WELCOME, std::vector<std::string>(), "Welcome to the Internet Relay Network");
            // sendWelcome(sender_client);
            std::cout << "Welcome Message sent to "  << sender_client->getRealname() << " fd "  << sender_client->getFd() << std::endl; 
        }


        // std::cout << "pollserver: recv from fd " << sender_fd << ":" << buf << std::endl;
        printf("pollserver: recv from fd %d: %.*s", sender_fd,
                nbytes, buf);
        if (std::string(buf, nbytes).find("\r\n") == std::string::npos)
            std::cout << "\n";
    //     // Send to everyone!
    //     for(int j = 0; j < *fd_count; j++) {
    //         int dest_fd = pfds[j].fd;

    //         if (dest_fd != listener && dest_fd != sender_fd) {
    //         // Except the listener and ourselves
    //             if (send(dest_fd, buf, nbytes, 0) == -1) {
    //                 perror("send");
    //             }
    //         }
    //     }
        (void)listener;
    }
}

/*
 * Process all existing connections.
 */
void Server::process_connections(int listener, int *fd_count, int *fd_size,
        struct pollfd **pfds)
{
    for(int i = 0; i < *fd_count; i++) {

        // Check if someone's ready to read
        if ((*pfds)[i].revents & (POLLIN | POLLHUP)) {
            // We got one!!

            if ((*pfds)[i].fd == listener) {
                // If we're the listener, it's a new connection
                handle_new_connection(listener, fd_count, fd_size,
                        pfds);
            } else {
                // Otherwise we're just a regular client
                handle_client_data(listener, fd_count, *pfds, &i);
            }
        }
    }
}

std::vector<Message>parseMessage(std::string &data)
{
    std::vector<Message>messages;
    
    size_t pos;
    while ((pos = data.find("\r\n")) != std::string::npos)
    {
        Message tmp;
        tmp.raw = data.substr(0, pos);
        messages.push_back(tmp);
        data.erase(0, pos + 2);
    }
    for (size_t i = 0; i < messages.size(); i++)
    {
            std::string msg = messages[i].raw;
            // std::cout << "RAW > " << msg << std::endl;
            std::string trailing;
        pos = msg.find(" :");
        if (pos != std::string::npos) {
            trailing = msg.substr(pos + 2);
            msg = msg.substr(0, pos);
            // std::cout << "TRAILING > " << trailing << std::endl;
        }
        pos = msg.find(" ");
        messages[i].command = msg.substr(0, pos);
        // std::cout << "COMMAND > " << messages[i].command << std::endl;
        msg.erase(0, pos + 1);

        std::stringstream ss(msg);
        std::string word;
        while (ss >> word)
            messages[i].params.push_back(word);
        if (!trailing.empty())
            messages[i].params.push_back(trailing);
        // for (size_t j = 0; j < messages[i].params.size(); j++) {
        //     std::cout << "PARAMS " << j << " > " << messages[i].params[j] << std::endl;
        // }
    }

    return messages;
}

//Send by client on first connexion, ignore it
void    Server::cmdCap(Client *client, std::vector<std::string> params) {
    (void)client;
    (void)params;
    std::cout << "CAP command called" << std::endl;
}
//Set Nickname
void    Server::cmdNick(Client *client, std::vector<std::string> params) {
    std::cout << "NICK command called" << std::endl;
    if (!isNickValid(params[0])) {
        std::cout << "NICK is not valid" << std::endl;
        client->setNick("");
        sendReplyFromServer(client, ERR_ERRONUSNICKNAME,  params, "Erroneous nickname");
        return ; 
    }
    if (isNickInUse(params[0], client->getFd(), clients)) {
        client->setNick("");
        sendReplyFromServer(client, ERR_NICKNAMEINUSE, params, "Nickname is already in use");
        return ;
    }
    client->setNick(params[0]);
    if (!client->getStateHasNick())
        client->setStateHasNick(true);
}
//See if it match with server password 
void    Server::cmdPass(Client *client, std::vector<std::string> params) {
    std::cout << "PASS command called" << std::endl;
    if (this->_server_password == params[0])
    {
        std::cout << "Password OK." << std::endl;
        client->setStatePass(true);
    }
    else
        std::cout << "Incorrect password. Try again." << std::endl;
}
//Set User <user><hostname><servername>:<realname>
void    Server::cmdUser(Client *client, std::vector<std::string> params) {
    if (!client->getStatePass())
    {
        std::cout << "You must first find the good password." << std::endl;
        return ;
    }
    if (!client->getStateHasNick())
    {
        std::cout << "You must have a nickname" << std::endl;
        return ;
    }
    if (params.size() != 4)
    {
        std::cout << "You must have 4 arguments." << std::endl;
        return ;
    }
    client->setUsername(params[0]);
    client->setHostname(params[1]);
    client->setServername(params[2]);
    client->setRealname(params[3]);
    client->setStateHasUser(true);
    std::cout << "USER command called" << std::endl;
}
//If client send PING answer with PONG
void    Server::cmdPing(Client *client, std::vector<std::string> params) {
    char msg[] = ":ircserver PONG :ircserver\r\n";
    if (send(client->getFd(), msg, strlen(msg), 0) == -1)
        perror("send");
    std::cout << "PING command callled" << std::endl;
    (void)params;
}
//
void    Server::cmdPong(Client *client, std::vector<std::string> params) {
    std::cout << "PONG command called" << std::endl;
    (void)params;
    (void)client;
}

//Send message to a target : PRIVMSG <target>:<text>
void    Server::cmdPrivMsg(Client *client, std::vector<std::string> params) {
    for (size_t i = 0; i < clients.size(); i++) {
        if (clients[i]->getNick() == params[0]) {
            sendReplyFromClient(client, clients[i], "PRIVMSG", params[1]);
            break;
        }
    }
    for (size_t i = 0; i < channel_list.size(); i++) {
        if (channel_list[i]->getName() == params[0]) {
            for (size_t j = 0; j < channel_list[i]->_users.size(); j++) {
                if (channel_list[i]->is_in_list(client, channel_list[i]->_users) && client != channel_list[i]->_users[j]) {
                    sendReplyFromClient(client, channel_list[i]->_users[j], "PRIVMSG", params[1]);
                }
            }
            break;
        }
    }
    (void)client;
}

// WHOIS cmd need to be answered with RPL_WHOISUSER, RPL_WHOISSERVER and RPL_ENDOFWHOIS
void    Server::cmdWhoIs(Client *client, std::vector<std::string> params) {

    Client *user;
    for (size_t i = 0; i < clients.size(); i++) {
        if (params[0] == clients[i]->getNick())
            user = clients[i];
    }
    std::vector<std::string> params_user;
    params_user.push_back(user->getNick());
    params_user.push_back(user->getUsername());
    params_user.push_back(user->getHostname());
    sendReplyFromServer(client, RPL_WHOISUSER, params_user, user->getRealname());
    std::vector<std::string> params_server;
    params_server.push_back(user->getNick());
    params_server.push_back(_name);
    sendReplyFromServer(client, RPL_WHOISSERVER, params_server, "Simple IRC server");
    params_server.erase(params_server.end());
    sendReplyFromServer(client, RPL_ENDOFWHOIS, params_server, "End of WHOIS list");
}

void    Server::sendReplyFromServer(Client *client, std::string code, std::vector<std::string> params,std::string trailing)
{
    std::string params_str;
    for (size_t i = 0; i < params.size(); i++) {
        params_str = params_str + params[i];
        if (i + 1 != params.size())
            params_str = params_str + " ";
    }
    std::string reply = ":ircserver " + code + " " + client->getNick() ;\
    if (!params.empty())
        reply = reply + " " + params_str;
    reply = reply + " :" + trailing + "\r\n";
    std::cout << "SEND >" << reply << std::endl;
    if (send(client->getFd(), reply.c_str(), reply.size(), 0) == -1)
        perror("send"); 
}

void    Server::sendReplyFromClient(Client *sender, Client *receiver, std::string command, std::string message)
{
    std::string reply;
    reply = ":" + sender->getNick() + "!" + sender->getUsername() + "@" + sender->getHostname();
    reply = reply + " " + command +  + " " + receiver->getNick() +  " :" + message + "\r\n";
    std::cout << "SEND >" << reply << std::endl;
    if (send(receiver->getFd(), reply.c_str(), reply.size(), 0) == -1)
        perror("send");
}

void    Server::removeClient(Client *client)
{
    std::vector<Channel *>::iterator it = channel_list.begin();
    std::vector<Client *>::iterator it2 = clients.begin();

    while (it != channel_list.end())
    {
        if ((*it)->is_in_list(client, (*it)->_users))
            (*it)->remove_from_channel(client);
        it++;
    }
    while (it2 != clients.end() && *it2 != client)
        it2++;
    if (it2 != clients.end())
        clients.erase(it2);
    delete client;
}

void    Server::cmdJoin(Client *client, std::vector<std::string> params)
{
    std::cout << "JOIN command called" << std::endl;
    if (!existing_channel(params[0], channel_list))
    {
        Channel *new_channel = new Channel(params[0]);
        sendReplyFromServer(client, RPL_CREATED, params, new_channel->getName() + " has been created.");
        channel_list.push_back(new_channel);
        new_channel->_users.push_back(client);
        new_channel->_operator.push_back(client);
    }
    else
    {
        std::vector<Channel *>::iterator it = channel_list.begin();
        while ((*it)->getName() != params[0])
            it++;
        if (!(*it)->is_in_list(client, (*it)->_users))
            (*it)->_users.push_back(client);
        std::cout << "_users.size() = " << (*it)->_users.size() << std::endl;
        std::cout << params[0] << " is an existing channel." << std::endl;
    }
}