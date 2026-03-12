#include "Client.hpp"

Client::Client(): _password_ok(false), _registered(false) {}

Client::~Client() {}

void    Client::setFd(const int fd) {
    _fd = fd;
}

void    Client::setNick(const std::string nick) {
    _nick = nick;
}

void    Client::setUsername(const std::string username) {
    _username = username;
}

void    Client::setHostname(const std::string hostname) {
    _hostname = hostname;
}

void    Client::setServername(const std::string servername) {
    _servername = servername;
}

void    Client::setRealname(const std::string realname) {
    _realname = realname;
}

void    Client::setPfd(struct pollfd *pfd) {
    _pfd = pfd;
}

void    Client::setStatePass(const bool password_ok) {
    _password_ok = password_ok;
}

void    Client::setStateRegister(const bool registered) {
    _registered = registered;
}

int           Client::getFd() {
    return (_fd);
}

const std::string   Client::getNick() {
    return (_nick);
}

const std::string   Client::getUsername() {
    return (_username);
}

const std::string   Client::getHostname() {
    return (_hostname);
}
const std::string   Client::getServername() {
    return (_servername);
}
const std::string   Client::getRealname() {
    return (_realname);
}

const struct pollfd   *Client::getPfd() {
    return (_pfd);
}

bool  Client::getStatePass() {
    return (_password_ok);
}
bool  Client::getStateRegister() {
    return (_registered);
}
