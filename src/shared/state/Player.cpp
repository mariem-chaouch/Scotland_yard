
#include "Player.h"

#include "GameState.h"
#include "MrX.h"

namespace state {

    Player::Player(const std::string& color) : color(color), currentStationId(0) {}

    Player::~Player() = default;

    std::string Player::getColor() const {
        return color;
    }

    std::string Player::getDisplayName() const
    {
        if (dynamic_cast<const MrX*>(this) != nullptr)
            return "Mister X";

        const std::string playerColor = getColor();

        if (playerColor == "blue")   return "Blue detective";
        if (playerColor == "red")    return "Red detective";
        if (playerColor == "green")  return "Green detective";
        if (playerColor == "yellow") return "Yellow detective";

        return playerColor + " detective";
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
    void Player::setColor(const std::string& colorToSet) {
        color = colorToSet;
    }

    void Player::setCurrentStationId(int newStationId) {
        currentStationId = newStationId;
    }

    void Player::reset() { currentStationId = GameState::NO_STATION_ID; }
}
