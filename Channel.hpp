#ifndef CHANNEL_HPP
#define CHANNEL_HPP

#include "Client.hpp"
#include <iostream>
#include <bits/stdc++.h>
#include <vector>

class Channel
{
    public :
        Channel(const std::string name);
        ~Channel();
        void execCommand(const std::string command);
        bool is_in_list(const std::string username);

        std::vector<Client *> _operator;
        std::vector<Client *> _users;
        std::vector<Client *> _invite;
        std::vector<Client *> _voice;
    private :

    std::string _name;
    std::string _type;
};

bool is_in_charset(int carac, const std::string charset);
bool valid_channel_name(const std::string channel_name);
void execJoin(const std::string name);

#endif