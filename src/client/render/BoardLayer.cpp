#include "BoardLayer.h"
#include <SFML/Graphics.hpp>
#include <iostream>
#include <algorithm>
#include <cmath>
#include <optional>
#include <stdexcept>

#include "state/MrX.h"

namespace {
    constexpr float FULL_TURN = 360.f;
    constexpr float PI = 3.14159265358979f;

    // Ordre des secteurs dans l'image, à partir du haut, dans le sens horaire
    constexpr state::Ticket MRX_SECTORS[] = {
        state::TaxiTicket, state::BlackTicket, state::TrainTicket, state::BusTicket};
    constexpr state::Ticket DETECTIVE_SECTORS[] = {
        state::TaxiTicket, state::TrainTicket, state::BusTicket};
}

namespace render {

    constexpr int STATION_COUNT = 199;
    constexpr int MAP_SPRITE = 0;

    constexpr int SELECTION_3_START = 1;
    constexpr int SELECTION_4_START = 4;

    constexpr int STATION_SPRITE_START = 8;

    constexpr float STATION_RADIUS = 10.f;
    constexpr float SELECTION_RADIUS = 60.f;

    bool showSelection;
    sf::Vector2f selectionPosition;
    sf::Font stationFont;

    BoardLayer::BoardLayer(const state::GameState& gameState) : Layer(gameState), selectedStationId(-1)
    {
    }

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

        //Selection Buttons
        showSelection = false;
        selectionPosition = {0.f,0.f};

        loadTextureFromFile("selection3_train.png");
        sprites.emplace_back(*textures.back());
        loadTextureFromFile("selection3_taxi.png");
        sprites.emplace_back(*textures.back());
        loadTextureFromFile("selection3_bus.png");
        sprites.emplace_back(*textures.back());

        loadTextureFromFile("selection4_train.png");
        sprites.emplace_back(*textures.back());
        loadTextureFromFile("selection4_taxi.png");
        sprites.emplace_back(*textures.back());
        loadTextureFromFile("selection4_bus.png");
        sprites.emplace_back(*textures.back());
        loadTextureFromFile("selection4_black.png");
        sprites.emplace_back(*textures.back());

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
        const int mapYoffset = 85;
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
        if (showSelection)
        {
            auto* mrx = dynamic_cast<state::MrX*>(gameState.getCurrentPlayer());

            auto selection_size = sprites[4].getTexture()->getSize();
            if (mrx)
            {
                // Roue à 4 parts : taxi, métro, bus, noir
                for (int i = 0; i < 4; ++i)
                {
                    sprites[SELECTION_4_START + i].setPosition(
                        selectionPosition.x - selection_size.x / 2,
                        selectionPosition.y - selection_size.y / 2
                    );
                    target.draw(sprites[SELECTION_4_START + i]);
                }
            }
            else
            {
                for (int i = 0; i < 3; ++i)
                {
                    sprites[i + 1].setPosition(
                        selectionPosition.x - selection_size.x / 2,
                        selectionPosition.y - selection_size.y / 2
                    );
                    target.draw(sprites[SELECTION_3_START + i]);
                }
            }
        }
    }

    sf::FloatRect BoardLayer::getMapBounds() const
    {
        if (sprites.empty()) {
            return sf::FloatRect();
        }

        return sprites[0].getGlobalBounds();
    }

    void showSelectionAt(sf::Vector2f position)
    {
        showSelection = true;
        selectionPosition = position;
    }

    void hideSelection()
    {
        showSelection = false;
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
                    showSelectionAt({x, y});
                    return true;
                }
            }
            catch (const std::invalid_argument&)
            {
                // Station doesn't exist
            }
        }

        hideSelection();
        selectedStationId = -1;
        return false;
    }

    std::optional<state::Ticket> BoardLayer::getTicketFromSelection(sf::Vector2f clickPosition)
    {
        if (!showSelection) {
            return std::nullopt;
        }

        const float dx = clickPosition.x - selectionPosition.x;
        const float dy = clickPosition.y - selectionPosition.y;
        if (std::hypot(dx, dy) > SELECTION_RADIUS) {
            return std::nullopt;                    // clic hors de la roue
        }

        float angle = std::atan2(dy, dx) * 180.f / PI + 90.f;
        if (angle < 0.f) {
            angle += FULL_TURN;
        }
        if (angle >= FULL_TURN) {
            angle -= FULL_TURN;
        }

        hideSelection();

        const bool isMrX = dynamic_cast<const state::MrX*>(gameState.getCurrentPlayer()) != nullptr;
        if (isMrX) {
            return MRX_SECTORS[static_cast<int>(angle / 90.f)];
        }
        return DETECTIVE_SECTORS[static_cast<int>(angle / 120.f)];
    }
}