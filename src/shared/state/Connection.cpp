//
// Created by 33651 on 15/10/2026.
//
#include "Connection.h"

state::Connection::Connection(): mean (Transport::Taxi) {}

state::Connection::Connection(Transport mean): mean (mean) {}

state::Connection::~Connection() = default;

state::Transport state::Connection::getTransport() const{
    return mean;
}
