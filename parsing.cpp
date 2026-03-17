#include "Client.hpp"
#include "Server.hpp"
#include "utils.hpp"

bool is_digit(const char *av)
{
    int i = 0;
    while (av[i])
    {
        if (av[i] < '0' || av[i] > '9')
            return false;
        i++;
    }
    return true;
}

bool nickname_in_list(const std::string nickname, std::vector<Client *> clients)
{
    std::vector<Client *>::iterator it = clients.begin();
    while (it != clients.end())
    {
        if ((*it)->getNick() == nickname)
        {
            std::cerr << nickname << " is already taken." << std::endl;
            return true;
        }
        it++;
    }
    return false;
}

bool existing_channel(const std::string name, std::vector<Channel *> channel_list)
{
    std::vector<Channel *>::iterator it = channel_list.begin();
    while (it != channel_list.end())
    {
        if ((*it)->getName() == name)
            return true;
        it++;
    }
    return false;
}