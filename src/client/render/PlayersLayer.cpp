#include <algorithm>
#include <string>

#include "PlayersLayer.h"
#include "state/Detective.h"
#include "state/MrX.h"
#include "BoardLayer.h"
#include <SFML/Graphics.hpp>

namespace render {

    constexpr float MARKER_SIZE = 12.f;

    PlayersLayer::PlayersLayer(
        const state::GameState& gameState,
        const BoardLayer& boardLayer
    )
        : gameState(gameState),
          boardLayer(boardLayer)
    {}

    void PlayersLayer::init()
    {
        const std::vector<std::string> colors = {
            "blue", "red", "green", "yellow","white"
        };

        for (const auto& color : colors)
        {
            loadTextureFromFile("player_" + color + ".png");
            sprites.emplace_back(*textures.back());
        }
        update();
    }

    static sf::Color toSfColor(const std::string& name)
    {
        if (name == "blue")   return sf::Color::Blue;
        if (name == "red")    return sf::Color::Red;
        if (name == "green")  return sf::Color::Green;
        if (name == "yellow") return sf::Color::Yellow;
        return sf::Color::White;
    }

    static void drawMarkers(sf::RenderTarget& target, const sf::FloatRect& bounds,
                            float x, float y, sf::Color color)
    {
        sf::ConvexShape bottomMarker(3);
        bottomMarker.setPoint(0, {MARKER_SIZE, 0.f});
        bottomMarker.setPoint(1, {0.f, MARKER_SIZE});
        bottomMarker.setPoint(2, {MARKER_SIZE * 2.f, MARKER_SIZE});
        bottomMarker.setFillColor(color);
        bottomMarker.setPosition(x - MARKER_SIZE, bounds.top + bounds.height);
        target.draw(bottomMarker);

        sf::ConvexShape leftMarker(3);
        leftMarker.setPoint(0, {MARKER_SIZE, MARKER_SIZE});
        leftMarker.setPoint(1, {0.f, 0.f});
        leftMarker.setPoint(2, {0.f, MARKER_SIZE * 2.f});
        leftMarker.setFillColor(color);
        leftMarker.setPosition(bounds.left - MARKER_SIZE, y - MARKER_SIZE);
        target.draw(leftMarker);
    }


    void PlayersLayer::draw(sf::RenderTarget& target)
    {
        const auto currentPlayer = gameState.getCurrentPlayer();

        // AFFICHAGE DES DETECTIVES
        for (auto* player : gameState.getPlayers())
        {
            if (player == nullptr)
                continue;

            if (auto* mrx = dynamic_cast<state::MrX*>(player)) {
                const int stationId = (player == currentPlayer)
                    ? mrx->getCurrentStationId()
                    : mrx->getLastKnownStationId();

                if (stationId == state::MrX::NEVER_SEEN)
                    continue;

                drawPawn(target, stationId, sf::Color::White);
            }
            else {
                drawPawn(
                    target,
                    player->getCurrentStationId(),
                    toSfColor(player->getColor())
                );
            }
        }
    }

    void PlayersLayer::drawPawn(
            sf::RenderTarget& target,
            int stationId,
            sf::Color color
        ) {

        // Find corresponding texture
        int textureIndex;

        if (color == sf::Color::Blue)
            textureIndex = 0;
        else if (color == sf::Color::Red)
            textureIndex = 1;
        else if (color == sf::Color::Green)
            textureIndex = 2;
        else if (color == sf::Color::Yellow)
            textureIndex = 3;
        else if (color == sf::Color::White)
            textureIndex = 4;
        else
            return;

        const auto& station =
            gameState.getBoard().getStation(stationId);

        const auto position = station.getPosition();

        const sf::FloatRect bounds = boardLayer.getMapBounds();

        const float x = bounds.left + position.x * bounds.width;
        const float y = bounds.top + position.y * bounds.height;

        sf::Sprite* pawn = &sprites[textureIndex];

        // Center the texture on the station
        const sf::FloatRect spriteBounds = pawn->getLocalBounds();

        pawn->setOrigin(
            spriteBounds.left + spriteBounds.width / 2.f,
            spriteBounds.top + spriteBounds.height / 2.f + 6
        );

        pawn->setPosition(x, y);

        target.draw(*pawn);

        drawMarkers(target, bounds, x, y, color);
    }

    void PlayersLayer::update()
    {
    }

}
