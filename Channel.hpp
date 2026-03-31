#ifndef CHANNEL_HPP
#define CHANNEL_HPP

#include "Client.hpp"
#include <iostream>
#include <bits/stdc++.h>
#include <vector>

class Channel
{
    public :
        Channel(std::string name);
        ~Channel();
        std::string getName() const;
        std::string getPassword() const;
        void execCommand(const std::string command);
        bool is_in_list(const Client *client, std::vector<Client *> client_list);
        void remove_from_channel(const Client *client);

        std::vector<Client *> _operator;
        std::vector<Client *> _users;
        std::vector<Client *> _invite;
        std::vector<Client *> _voice;

        std::string            topic;
        bool                   inviteOnly;

    private :

    std::string _name;
    std::string _type;
    std::string _password;
};

bool is_in_charset(int carac, const std::string charset);
bool isChannelNameValid(const std::string channel_name);

#endif