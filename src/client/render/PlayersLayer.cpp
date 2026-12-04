
#include <iostream>
#include <string>
#include <stdexcept>

#include "PlayersLayer.h"
#include "state/Detective.h"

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
            "blue", "red", "green", "yellow"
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

    void PlayersLayer::draw(sf::RenderTarget& target)
    {
        const sf::FloatRect bounds = boardLayer.getMapBounds();

    for (auto* player : gameState.getPlayers())
    {
        if (player == nullptr)
            continue;

        if (dynamic_cast<const state::Detective*>(player) == nullptr)
            continue;

        const std::string playerColor = player->getColor();

        sf::Color color = sf::Color::White;

        if (playerColor == "blue")
            color = sf::Color::Blue;
        else if (playerColor == "red")
            color = sf::Color::Red;
        else if (playerColor == "green")
            color = sf::Color(0,142,0);
        else if (playerColor == "yellow")
            color = sf::Color::Yellow;

        const auto& station = gameState.getBoard().getStation(
            player->getCurrentStationId()
        );

        const auto position = station.getPosition();

        const float x = bounds.left + position.x * bounds.width;
        const float y = bounds.top + position.y * bounds.height;

        // Draw player pawn
        drawPawn(target, player->getCurrentStationId(), playerColor);

        constexpr float markerSize = 12.f;

        // =====================================
        // Bottom marker (points upward)
        // =====================================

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

        // =====================================
        // Left marker (points right)
        // =====================================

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
    }

    void PlayersLayer::drawPawn(
            sf::RenderTarget& target,
            int stationId,
            const std::string& playerColor
        ) {
        // Find corresponding texture
        int textureIndex = -1;

        if (playerColor == "blue")
            textureIndex = 0;
        else if (playerColor == "red")
            textureIndex = 1;
        else if (playerColor == "green")
            textureIndex = 2;
        else if (playerColor == "yellow")
            textureIndex = 3;

        if (textureIndex == -1)
            return;

        const auto& station =
            gameState.getBoard().getStation(stationId);

        const auto position = station.getPosition();

        const sf::FloatRect bounds = boardLayer.getMapBounds();

        const float x = bounds.left + position.x * bounds.width;
        const float y = bounds.top + position.y * bounds.height - 6;

        sf::Sprite pawn(*textures[textureIndex]);

        // Center the texture on the station
        const sf::FloatRect spriteBounds = pawn.getLocalBounds();

        pawn.setOrigin(
            spriteBounds.left + spriteBounds.width / 2.f,
            spriteBounds.top + spriteBounds.height / 2.f
        );

        pawn.setScale(1,1);

        pawn.setPosition(x, y);

        target.draw(pawn);
    }

    void PlayersLayer::update()
    {
        std::cout << "PlayersLayer notified" << std::endl;
    }

} // namespace render
