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
        void execCommand(const std::string command);
        bool is_in_list(const Client *client, std::vector<Client *> client_list);
        void remove_from_channel(const Client *client);
        std::string topic;
        bool        inviteOnly;

        std::vector<Client *> _operator;
        std::vector<Client *> _users;
        std::vector<Client *> _invite;
        std::vector<Client *> _voice;
        bool        topicRestricted;
        std::string key;
        int         userLimit;

    private :
    std::string _name;
    std::string _type;
    
};

bool is_in_charset(int carac, const std::string charset);
bool valid_channel_name(const std::string channel_name);

#endif