//
// Created by eya on 10/20/26.
//
#include "Detective.h"

namespace state {

    Detective::Detective(const std::string& color)
        : Player(color), nb_taxi(INITIAL_NB_TAXI_TICKETS), nb_bus(INITIAL_NB_BUS_TICKETS), nb_train(INITIAL_NB_TRAIN_TICKETS) {}

    int Detective::getNbOfTickets(Ticket ticket) const
    {
        switch (ticket)
        {
            case TaxiTicket: return nb_taxi;
            case BusTicket: return nb_bus;
            case TrainTicket: return nb_train;
            default:  return 0;
        }
    }

    void Detective::useTransportTicket(Ticket ticket) {
        if (ticket == TaxiTicket && nb_taxi > 0)        nb_taxi--;
        else if (ticket == BusTicket && nb_bus > 0)     nb_bus--;
        else if (ticket == TrainTicket && nb_train > 0) nb_train--;
    }

    void Detective::reset() {
        Player::reset();
        nb_taxi  = INITIAL_NB_TAXI_TICKETS;
        nb_bus   = INITIAL_NB_BUS_TICKETS;
        nb_train = INITIAL_NB_TRAIN_TICKETS;
    }

}