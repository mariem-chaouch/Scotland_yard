#include "BoardLayer.h"
#include <SFML/Graphics.hpp>
#include <iostream>
#include <algorithm>
#include <cmath>
#include <optional>
#include <stdexcept>

#include "state/MrX.h"

namespace render {

    constexpr int STATION_COUNT = 199;
    constexpr int MAP_SPRITE = 0;
    constexpr int STATION_SPRITE_START = 1;
    constexpr float STATION_RADIUS = 10.f;

    static sf::Font stationFont;

    BoardLayer::BoardLayer(const state::GameState& gameState) : Layer(gameState), selectedStationId(-1){}

    int BoardLayer::getSelectedStationId() const
    {
        return selectedStationId;
    }

    void BoardLayer::init()
    {
        if (!stationFont.loadFromFile(RESOURCE_DIR "/arial.ttf"))
            throw std::runtime_error("Failed to load font");

        loadTextureFromFile("map.png");

        sprites.emplace_back(*textures[0]);

        ticketSelector.init();

        loadTextureFromFile("TrainStation.png");
        loadTextureFromFile("BusStation.png");
        loadTextureFromFile("TaxiStation.png");

        const auto& board = gameState.getBoard();

        for (int i = 1; i <= 199; ++i) {
            const auto& station = board.getStation(i);
            const auto mask = station.getTransportMask();

            if (mask & state::Train){
                sprites.emplace_back(*textures[STATION_SPRITE_START]);
                continue;
            }if (mask & state::Bus) {
                sprites.emplace_back(*textures[STATION_SPRITE_START + 1]);
                continue;
            }
            sprites.emplace_back(*textures[STATION_SPRITE_START + 2]);
        }
    }

    void BoardLayer::draw(sf::RenderTarget& target)
    {
        constexpr int mapYoffset = 85;
        const sf::Vector2u textureSize = textures[0]->getSize();
        const sf::Vector2u windowSize = target.getSize();

        if (textureSize.x == 0 || textureSize.y == 0)
            return;

        const float scaleX =
            static_cast<float>(windowSize.x) / textureSize.x;

        const float scaleY =
            static_cast<float>(windowSize.y - mapYoffset) / textureSize.y;

        // Use the smaller scale to fit the entire map.
        const float scale = std::min(scaleX, scaleY);

        sprites[0].setScale(scale, scale);

        // Center the map.
        const float width = textureSize.x * scale;
        const float height = textureSize.y * scale;

        sprites[0].setPosition(
            (windowSize.x - width),
            (windowSize.y - mapYoffset - height) / 2.f
        );

        target.draw(sprites[0]);

        const auto& bounds = getMapBounds();

        for (int id = 1; id <= STATION_COUNT; ++id)
        {
            const auto& station = gameState.getBoard().getStation(id);
            const auto position = station.getPosition();

            const float x = bounds.left + position.x * bounds.width;
            const float y = bounds.top + position.y * bounds.height;

            float spriteSize = 32.0f;
            sprites[STATION_SPRITE_START + id - 1].setScale(1,1);
            sprites[STATION_SPRITE_START + id - 1].setOrigin(spriteSize/2, spriteSize/2);
            sprites[STATION_SPRITE_START + id - 1].setPosition(x, y);
            target.draw(sprites[STATION_SPRITE_START + id - 1]);

            // Station ID
            sf::Text stationId;
            stationId.setFont(stationFont);
            stationId.setString(std::to_string(id));
            stationId.setCharacterSize(12);
            stationId.setFillColor(sf::Color(50,50,50));

            // Center the text inside the circle
            sf::FloatRect textBounds = stationId.getLocalBounds();

            stationId.setOrigin(
                textBounds.left + textBounds.width / 2.f,
                textBounds.top + textBounds.height / 2.f
            );

            stationId.setPosition(x, y);

            target.draw(stationId);
        }
    }

    void BoardLayer::drawSelection (sf::RenderTarget& target) {
        ticketSelector.draw(target);
    }

    sf::FloatRect BoardLayer::getMapBounds() const
    {
        if (sprites.empty()) {
            return {};
        }

        return sprites[0].getGlobalBounds();
    }

    bool BoardLayer::selectStationAt(sf::Vector2f clickPosition)
    {
        const auto bounds = getMapBounds();

        for (int id = 1; id < 200; ++id)
        {
            try
            {
                const auto& station = gameState.getBoard().getStation(id);
                const auto position = station.getPosition();

                const float x = bounds.left + position.x * bounds.width;
                const float y = bounds.top + position.y * bounds.height;

                const float dx = clickPosition.x - x;
                const float dy = clickPosition.y - y;

                const float distance = std::sqrt(dx * dx + dy * dy);

                if (distance <= STATION_RADIUS)
                {
                    selectedStationId = id;

                    const bool isMrX = dynamic_cast<const state::MrX*>(gameState.getCurrentPlayer()) != nullptr;
                    ticketSelector.show({x, y}, id, isMrX);
                    return true;
                }
            }
            catch (const std::invalid_argument&)
            {
                // Station doesn't exist
            }
        }

        ticketSelector.hide();
        selectedStationId = -1;
        return false;
    }

    std::optional<state::Ticket> BoardLayer::getTicketFromSelection(sf::Vector2f clickPosition){
        auto ticket = ticketSelector.ticketAt(clickPosition);
        if (ticket) {
            ticketSelector.hide();
        }
        return ticket;
    }

    void BoardLayer::setAllowedTickets(const std::set<state::Ticket>& tickets) {
        ticketSelector.setAllowedTickets(tickets);
    }
}