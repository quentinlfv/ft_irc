#include "Server.hpp"

//Send by client on first connexion, ignore it
void    Server::cmdCap(Client *client, std::vector<std::string> params) {
    (void)client;
    if (params.size() > 0 && params[0] == "LS") {
        std::string reply = ":ircserver CAP * LS :\r\n";
        send(client->getFd(), reply.c_str(), reply.size(), 0);
    } else if (params.size() > 0 && params[0] == "END") {
        // rien à faire
    }
    std::cout << "CAP command called" << std::endl;
}

//Set Nickname
void    Server::cmdNick(Client *client, std::vector<std::string> params) {
    std::cout << "NICK command called" << std::endl;
    if (!isNickValid(params[0])) {
        std::cout << "NICK is not valid" << std::endl;
        sendReplyFromServer(client, ERR_ERRONUSNICKNAME,  params, "Erroneous nickname");
        return ; 
    }
    if (isNickInUse(params[0], client->getFd(), clients)) {
        sendReplyFromServer(client, ERR_NICKNAMEINUSE, params, "Nickname is already in use");
        return ;
    }
    client->setNick(params[0]);
    if (!client->getStateHasNick())
        client->setStateHasNick(true);
}
//See if it match with server password 
void    Server::cmdPass(Client *client, std::vector<std::string> params) {
    std::cout << "PASS command calDoit ressembler à un hostname oled" << std::endl;
    if (this->_server_password == params[0])
        client->setStatePass(true);
    else {
        sendReplyFromServer(client, ERR_PASSWDMISMATCH, params, "Password incorrect");
    }
}

//Set User <user><hostname><servername>:<realname>
void    Server::cmdUser(Client *client, std::vector<std::string> params) {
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
    std::cout << "PING command called" << std::endl;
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
    if (params[1].empty()) {
        sendReplyFromServer(client, ERR_NOTEXTTOSEND, std::vector<std::string>(), "No text to send");
        return ;
    }
    for (size_t i = 0; i < clients.size(); i++) {
        if (clients[i]->getNick() == params[0]) {
            sendReplyFromClient(client, clients[i], "PRIVMSG", clients[i]->getNick(), params[1]);
            return ;
        }
    }
    for (size_t i = 0; i < channel_list.size(); i++) {
        if (channel_list[i]->getName() == params[0]) {
            for (size_t j = 0; j < channel_list[i]->_users.size(); j++) {
                if (channel_list[i]->is_in_list(client, channel_list[i]->_users) && client != channel_list[i]->_users[j]) {
                    sendReplyFromClient(client, channel_list[i]->_users[j], "PRIVMSG", channel_list[i]->getName(), params[1]);
                }
            }
            return ;
        }
    }
    std::vector<std::string> tmp;
    tmp.push_back(params[0]);
    sendReplyFromServer(client, ERR_NOSUCHNICK, tmp, "No such nick/channel");
}

void    Server::cmdNotice(Client *client, std::vector<std::string> params) {
    for (size_t i = 0; i < clients.size(); i++) {
        if (clients[i]->getNick() == params[0]) {
            sendReplyFromClient(client, clients[i], "NOTICE", std::string(),params[1]);
            break;
        }
    }
    
}

// WHOIS cmd need to be answered with RPL_WHOISUSER, RPL_WHOISSERVER and RPL_ENDOFWHOIS
void    Server::cmdWhoIs(Client *client, std::vector<std::string> params) {

    Client *user;
    std::vector<Client *>::iterator it = clients.begin();
    while (it != clients.end()) {
        if (params[0] == (*it)->getNick())
            user = (*it);
        it++;
    }
    if (it == clients.end()) {
        std::vector<std::string> tmp;
        tmp.push_back(params[0]);
        sendReplyFromServer(client, ERR_NOSUCHNICK, tmp, "No such nick/channel");
        return ;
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

void    Server::cmdJoin(Client *client, std::vector<std::string> params)
{
    std::cout << "JOIN command called" << std::endl;
    Channel *channel;
    if (!findChannel(params[0]))
    {
        channel = createChannel(client, params[0]);
    }
    else {
        channel = findChannel(params[0]);

        if (channel->inviteOnly && !channel->is_in_list(client, channel->_invite)) {
            std::vector<std::string> tmp; tmp.push_back(channel->getName());
            sendReplyFromServer(client, ERR_INVITEONLYCHAN, tmp, "Cannot join channel (+i)");
            return;
        }
        if (!channel->key.empty()) {
            std::string provided = (params.size() > 1) ? params[1] : "";
            if (provided != channel->key) {
                std::vector<std::string> tmp; tmp.push_back(channel->getName());
                sendReplyFromServer(client, ERR_BADCHANNELKEY, tmp, "Cannot join channel (+k)");
                return;
            }
        }
        if (channel->userLimit > 0 &&
            (int)channel->_users.size() >= channel->userLimit) {
            std::vector<std::string> tmp; tmp.push_back(channel->getName());
            sendReplyFromServer(client, ERR_CHANNELISFULL, tmp, "Cannot join channel (+l)");
            return;
        }
        channel->_users.push_back(client);
    }
    sendJoinToChan(client, channel);
    sendUsersInChannel(client, channel);
        sendJoinToChan(client, channel);
        sendUsersInChannel(client, channel);
}

void    Server::cmdKick(Client *client, std::vector<std::string> params)
{
    if (params.size() < 2) {
        std::vector<std::string> tmp;
        tmp.push_back("KICK");
        sendReplyFromServer(client, ERR_NEEDMOREPARAMS, tmp, "Not enough parameters");
        return ;
    }
    Channel *channel = findChannel(params[0]);
    if (!channel) {
        std::vector<std::string> tmp;
        tmp.push_back("KICK");
        sendReplyFromServer(client, ERR_NOSUCHSERVER, tmp, "No such channel");
        return;
    }
    if (!findClient(channel->_operator, client->getNick())) {
        std::vector<std::string> tmp;
        tmp.push_back(client->getNick());
        tmp.push_back(channel->getName());
        sendReplyFromServer(client, ERR_CHANOPRIVSNEEDED, tmp, "You're not channel operator");
        return ;
    }
    Client *kick = findClient(channel->_users, params[1]);
    if (!kick) {
        std::vector<std::string> tmp;
        tmp.push_back(params[1]);
        tmp.push_back(channel->getName());
        sendReplyFromServer(client, ERR_USERNOTINCHANNEL, tmp, "They aren't on that channel");
        return ;
    }
    std::string message = params[1];
    if (!params[2].empty())
        message += " :" + params[2];
    sendToChan(client, channel, "KICK", message);
    std::vector<Client *>::iterator it = channel->_users.begin();
    while ((*it)->getNick() != kick->getNick())
        it++;
    channel->_users.erase(it);
}

Channel    *Server::createChannel(Client *client, std::string name)
{
    Channel *new_channel = new Channel(name);
    channel_list.push_back(new_channel);
    new_channel->_users.push_back(client);
    new_channel->_operator.push_back(client);
    return (new_channel);
}

void    Server::sendJoinToChan(Client *client, Channel *channel)
{
    std::vector<Client *>::iterator it = channel->_users.begin();
    while (it != channel->_users.end()) {
        sendReplyFromClient(client, *it, "JOIN", channel->getName(), std::string());
        it++;
    }
}

void    Server::sendToChan(Client *client, Channel *channel, std::string command, std::string message)
{
    std::vector<Client *>::iterator it = channel->_users.begin();
    while (it != channel->_users.end()) {
        sendReplyFromClient(client, (*it), command, channel->getName(), message);
        it++;
    }
}

void    Server::sendUsersInChannel(Client *client, Channel *channel)
{
    std::vector<Client *>::iterator it = channel->_users.begin();
    std::string list;
    while (it != channel->_users.end()) {
        if (findClient(channel->_operator, (*it)->getNick()))
            list += "@";
        list += (*it)->getNick();
        it++;
        if (it != channel->_users.end())
            list += " ";
    }
    std::vector<std::string> params;
    params.push_back("=");
    params.push_back(channel->getName());
    sendReplyFromServer(client, RPL_NAMREPLY, params, list);
    params.erase(params.begin());
    sendReplyFromServer(client, RPL_ENDOFNAMES, params, "End of NAMES list");
}