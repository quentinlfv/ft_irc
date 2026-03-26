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