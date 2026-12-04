#include "BoardLayer.h"
#include <SFML/Graphics.hpp>
#include <iostream>
#include <algorithm>
#include <cmath>        // std::sqrt, std::atan2
#include <stdexcept>    // std::runtime_error, std::invalid_argument

#include "state/MrX.h"

#define RADIUS 10.f

using namespace std;

namespace render {

    bool showSelection;
    sf::Vector2f selectionPosition;
    sf::Font stationFont;

    BoardLayer::BoardLayer(const state::GameState& gameState)
    : gameState(gameState), selectedStationId(-1) {}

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
        loadTextureFromFile("selection3_taxi.png");
        loadTextureFromFile("selection3_bus.png");

        loadTextureFromFile("selection4_train.png");
        loadTextureFromFile("selection4_taxi.png");
        loadTextureFromFile("selection4_bus.png");
        loadTextureFromFile("selection4_black.png");

        sprites.emplace_back(*textures[1]);
        sprites.emplace_back(*textures[2]);
        sprites.emplace_back(*textures[3]);

        sprites.emplace_back(*textures[4]);
        sprites.emplace_back(*textures[5]);
        sprites.emplace_back(*textures[6]);
        sprites.emplace_back(*textures[7]);

        loadTextureFromFile("TrainStation.png");
        loadTextureFromFile("BusStation.png");
        loadTextureFromFile("TaxiStation.png");

        const auto& board = gameState.getBoard();

        for (int i = 1; i <= 199; ++i) {
            const auto& station = board.getStation(i);
            const auto mask = station.getTransportMask();
            cout<< "id " <<i << " " << board.getStation(i).getTransportMask() << endl;

            if (mask & state::Train){
                sprites.emplace_back(*textures[8]);

                cout<< sprites.size() << endl;
                continue;
            }if (mask & state::Bus) {
                sprites.emplace_back(*textures[9]);

                cout<< sprites.size() << endl;
                continue;
            }
            sprites.emplace_back(*textures[10]);

            cout<< sprites.size() << endl;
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

        for (int id = 1; id <= 199; ++id)
        {
            const auto& station = gameState.getBoard().getStation(id);
            const auto position = station.getPosition();

            const float x = bounds.left + position.x * bounds.width;
            const float y = bounds.top + position.y * bounds.height;

            float spriteSize = 32.0f;
            sprites[7 + id].setScale(1,1);
            sprites[7 + id].setOrigin(spriteSize/2, spriteSize/2);
            sprites[7 + id].setPosition(x, y);
            target.draw(sprites[7 + id]);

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
                    sprites[i + 4].setPosition(
                        selectionPosition.x - selection_size.x / 2,
                        selectionPosition.y - selection_size.y / 2
                    );
                    target.draw(sprites[i + 4]);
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
                    target.draw(sprites[i + 1]);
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

                if (distance <= RADIUS)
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

    int BoardLayer::getTransportFromSelection(sf::Vector2f clickPosition)
    {
        if (!showSelection)
            return -1;

        auto* mrx = dynamic_cast<state::MrX*>(gameState.getCurrentPlayer());

        const float buttonSize = 120.f;
        const float radius = buttonSize / 2.f;

        float dx = clickPosition.x - selectionPosition.x;
        float dy = clickPosition.y - selectionPosition.y;

        // Check if the click is inside the wheel
        float distance = std::sqrt(dx * dx + dy * dy);

        if (distance > radius)
            return -1;

        // Calculate angle in degrees
        float angle = (std::atan2(dy, dx) * 180.f / 3.14159265f) + 90 ;

        // Convert negative angles to [0, 360)
        if (angle < 0)
            angle += 360.f;

        const float sector = mrx ? 90.f : 120.f;
        const int maxIndex = mrx ? 3 : 2;

        hideSelection();

        // 0 = taxi, 1 = noir, 2 = bus, 3 = train (seulement si la roue en a 4)
        return std::min(static_cast<int>(angle / sector), maxIndex);

    }
}