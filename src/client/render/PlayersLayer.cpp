
#include <iostream>
#include <string>

#include "PlayersLayer.h"
#include "state/Detective.h"
#include "state/MrX.h"
#include "BoardLayer.h"
#include <SFML/Graphics.hpp>


namespace render {

PlayersLayer::PlayersLayer(
    const state::GameState& gameState,
    const BoardLayer& boardLayer
)
    : gameState(gameState),
      boardLayer(boardLayer)
{
}

void PlayersLayer::init()
{
    // TODO: Load player textures.
}

static sf::Color toSfColor(const std::string& name)
{
    if (name == "blue")   return sf::Color::Blue;
    if (name == "red")    return sf::Color::Red;
    if (name == "green")  return sf::Color::Green;
    if (name == "yellow") return sf::Color::Yellow;
    return sf::Color::White;
}


void PlayersLayer::draw(sf::RenderTarget& target)
{
    const auto& board = gameState.getBoard();
    sf::FloatRect bounds = boardLayer.getMapBounds();
    const auto currentPlayer = gameState.getCurrentPlayer();

    // ========================================
    // AFFICHAGE DES DETECTIVES
    // ========================================

    for (auto* player : gameState.getPlayers()) {
        if (player == nullptr)
            continue;

        auto* mrx = dynamic_cast<state::MrX*>(player);
        if (mrx != nullptr) {
            bool currentPlayerIsMrX = (player == currentPlayer);
            if (currentPlayerIsMrX) {
                drawPawn(target, mrx->getCurrentStationId(), sf::Color::White);
            } else {
                int last = mrx->getLastKnownStationId();
                if (last != state::MrX::NEVER_SEEN) {
                    drawPawn(target, last, sf::Color::White);
                }
            }
            continue;
        }

        // Détectives
        drawPawn(target, player->getCurrentStationId(), toSfColor(player->getColor()));
    }
}

void PlayersLayer::drawPawn(
    sf::RenderTarget& target,
    int stationId,
    sf::Color color
)
{
    const auto& station =
        gameState.getBoard().getStation(stationId);

    const auto position = station.getPosition();

    sf::FloatRect bounds = boardLayer.getMapBounds();

    float x = bounds.left
            + position.x * bounds.width;

    float y = bounds.top
            + position.y * bounds.height;

    constexpr float radius = 10.f;

    sf::CircleShape pawn(radius);

    pawn.setOrigin(radius, radius);
    pawn.setPosition(x, y);

    pawn.setFillColor(color);
    pawn.setOutlineThickness(2.f);
    pawn.setOutlineColor(sf::Color::Black);

    target.draw(pawn);
}
    void PlayersLayer::update()
    {
        std::cout << "PlayersLayer notified" << std::endl;
    }

} // namespace render
