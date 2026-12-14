//
// Created by eya on 10/20/26.
//
#include "MrX.h"

#include "Detective.h"

namespace state {

    MrX::MrX(const std::string& color)
        : Player(color), nb_black_tickets(INITIAL_NB_BLACK_TICKETS), nb_double_tickets(INITIAL_NB_DOUBLE_TICKETS), last_known_station_id(NEVER_SEEN) {}

    void MrX::useDoubleTicket() {
        if (nb_double_tickets > 0) nb_double_tickets--;
    }

    int MrX::getNbOfTickets(Ticket ticket) const
    {
        switch (ticket)
        {
            case BlackTicket: return nb_black_tickets;
            case TaxiTicket:
            case BusTicket:
            case TrainTicket: return UNLIMITED_TICKETS;
            default:  return INVALID_TICKET;
        }

    }

    bool MrX::hasDoubleTicket() const{
        return nb_double_tickets > 0;
    }

    // Mister X prend taxi/bus/métro dans la pioche commune : seul le Black Ticket se décompte
    void MrX::useTransportTicket(Ticket ticket) {
        history.emplace_back(currentStationId, ticket);
        if (ticket == BlackTicket && nb_black_tickets > 0) nb_black_tickets--;
    }

    std::vector<std::pair<int, Ticket>> MrX::getHistory() const{
        return history;
    }
    int MrX::getLastKnownStationId() const {
        return last_known_station_id;
    }

    void MrX::setLastKnownStationId(int id) {
        last_known_station_id = id;
    }

    int MrX::getNbDoubleTicket() const {
        return nb_double_tickets;
    }

    void MrX::reset() {
        Player::reset();
        nb_black_tickets  = INITIAL_NB_BLACK_TICKETS;
        nb_double_tickets = INITIAL_NB_DOUBLE_TICKETS;
        last_known_station_id = NEVER_SEEN;
        history.clear();
    }
}
