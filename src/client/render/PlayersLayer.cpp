
#include <iostream>
#include <string>

#include "PlayersLayer.h"
#include "state/Detective.h"
#include "state/MrX.h"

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
        const std::vector<std::string> colors = {
            "blue", "red", "green", "yellow","white"
        };

        for (const auto& color : colors)
        {
            auto texture = std::make_unique<sf::Texture>();

            const std::string path =
                std::string(RESOURCE_DIR) + "/player_" + color + ".png";

            if (!texture->loadFromFile(path))
                throw std::runtime_error("Failed to load " + path);

            textures.push_back(std::move(texture));
        }
        std::cout << "PlayersLayer initialized. Textures loaded: "
          << textures.size() << '\n';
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

        // AFFICHAGE DES DETECTIVES
        for (auto* player : gameState.getPlayers())
        {
            if (player == nullptr)
                continue;

            auto* mrx = dynamic_cast<state::MrX*>(player);

            if (mrx != nullptr) {
                if (bool currentPlayerIsMrX = (player == currentPlayer)) {
                    drawPawn(target, mrx->getCurrentStationId(), sf::Color::White);
                } else {
                    int last = mrx->getLastKnownStationId();
                    if (last != state::MrX::NEVER_SEEN) {
                        drawPawn(target, last, sf::Color::White);
                    }
                }
                continue;
            }

            // Detectives
            drawPawn(target, player->getCurrentStationId(), toSfColor(player->getColor()));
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

        sf::Sprite pawn(*textures[textureIndex]);

        // Center the texture on the station
        const sf::FloatRect spriteBounds = pawn.getLocalBounds();

        pawn.setOrigin(
            spriteBounds.left + spriteBounds.width / 2.f,
            spriteBounds.top + spriteBounds.height / 2.f + 6
        );

        pawn.setScale(1,1);

        pawn.setPosition(x, y);

        target.draw(pawn);

        constexpr float markerSize = 12.f;

        // Bottom marker (points upward)
        sf::ConvexShape bottomMarker(3);

        bottomMarker.setPoint(0, {markerSize, 0.f});
        bottomMarker.setPoint(1, {0.f, markerSize});
        bottomMarker.setPoint(2, {markerSize * 2.f, markerSize});

        bottomMarker.setFillColor(color);

        bottomMarker.setPosition(
            x - markerSize,
            bounds.top + bounds.height
        );

        target.draw(bottomMarker);

        // Left marker (points right)
        sf::ConvexShape leftMarker(3);

        leftMarker.setPoint(0, {markerSize, markerSize});
        leftMarker.setPoint(1, {0.f, 0.f});
        leftMarker.setPoint(2, {0.f, markerSize * 2.f });

        leftMarker.setFillColor(color);

        leftMarker.setPosition(
            bounds.left - markerSize,
            y - markerSize
        );

        target.draw(leftMarker);
    }

    void PlayersLayer::update()
    {
        std::cout << "PlayersLayer notified" << std::endl;
    }

} // namespace render
