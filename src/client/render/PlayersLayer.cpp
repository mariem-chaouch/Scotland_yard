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
        // update() only invalidates the cache. Build it lazily here, when the
        // current state is actually needed for rendering.
        if (sprites.empty() && textures.size() >= 5)
        {
            const auto currentPlayer = gameState.getCurrentPlayer();
            for (auto* player : gameState.getPlayers())
            {
                sf::Sprite pawn;
                if (player != nullptr)
                {
                    int stationId = player->getCurrentStationId();
                    if (auto* mrX = dynamic_cast<state::MrX*>(player))
                        stationId = player == currentPlayer
                            ? mrX->getCurrentStationId()
                            : mrX->getLastKnownStationId();

                    if (stationId != state::MrX::NEVER_SEEN)
                    {
                        std::size_t textureIndex = 4;
                        const std::string colorName = player->getColor();
                        if (colorName == "blue") textureIndex = 0;
                        else if (colorName == "red") textureIndex = 1;
                        else if (colorName == "green") textureIndex = 2;
                        else if (colorName == "yellow") textureIndex = 3;

                        pawn.setTexture(*textures[textureIndex]);
                        const auto& station = gameState.getBoard().getStation(stationId);
                        const auto position = station.getPosition();
                        pawn.setOrigin(pawn.getLocalBounds().width / 2.f,
                                       pawn.getLocalBounds().height / 2.f + 6.f);
                        pawn.setPosition(position.x, position.y);
                    }
                }
                sprites.push_back(std::move(pawn));
            }
        }

        const auto bounds = boardLayer.getMapBounds();
        const auto players = gameState.getPlayers();
        const std::size_t count = std::min(players.size(), sprites.size());

        for (std::size_t i = 0; i < count; ++i)
        {
            sf::Sprite pawn = sprites[i];
            if (pawn.getTexture() == nullptr || players[i] == nullptr)
                continue;

            // The cache stores normalized station coordinates. Map bounds
            // change when the window is drawn or resized, so resolve pixels
            // here rather than during update().
            const sf::Vector2f normalizedPosition = pawn.getPosition();
            const sf::Vector2f position(
                bounds.left + normalizedPosition.x * bounds.width,
                bounds.top + normalizedPosition.y * bounds.height);
            pawn.setPosition(position);
            target.draw(pawn);
            const sf::Color color = toSfColor(players[i]->getColor());
            drawMarkers(target, bounds, position.x, position.y, color);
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
        // Mark cached sprites stale. draw() rebuilds them from GameState on
        // the next frame.
        sprites.clear();
    }

}
