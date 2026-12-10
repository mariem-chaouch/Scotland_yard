
#include "Player.h"

#include "MrX.h"

namespace state {

    Player::Player(std::string color) : color(color), currentStationId(0) {}

    Player::~Player() {}

    std::string Player::getColor() const {
        return color;
    }

    std::string Player::getDisplayName() const
    {
        if (dynamic_cast<const MrX*>(this) != nullptr)
            return "Mister X";

        const std::string color = getColor();

        if (color == "blue")   return "Blue detective";
        if (color == "red")    return "Red detective";
        if (color == "green")  return "Green detective";
        if (color == "yellow") return "Yellow detective";

        return color + " detective";
    }

    int Player::getCurrentStationId() const {
        return currentStationId;
    }

    bool Player::makeMove(int destinationId, Ticket ticket) {
        currentStationId = destinationId;
        useTransportTicket(ticket);
        return true;
    }

    // Setters générés par dia2code
    void Player::setColor(const std::string& color) {
        this->color = color;
    }

    void Player::setCurrentStationId(int currentStationId) {
        this->currentStationId = currentStationId;
    }
}
