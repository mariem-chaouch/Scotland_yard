#include "BoardLayer.h"
#include <SFML/Graphics.hpp>
#include <iostream>
#include <algorithm>
#include <cmath>        // std::sqrt, std::atan2
#include <stdexcept>    // std::runtime_error, std::invalid_argument

#define RADIUS 10.f

using namespace std;

namespace render {

    bool showSelection;
    sf::Vector2f selectionPosition;
    sf::Font stationFont;
    namespace {
        void drawSector(sf::RenderTarget& target, sf::Vector2f center, float radius,
                        float startDeg, float endDeg, sf::Color fill, const std::string& label)
        {
            const int steps = 20;
            const float pi = 3.14159265f;
            sf::ConvexShape shape(steps + 2);
            shape.setPoint(0, center);
            for (int i = 0; i <= steps; ++i)
            {
                const float deg = startDeg + (endDeg - startDeg) * i / steps;
                const float rad = deg * pi / 180.f;
                shape.setPoint(i + 1, {center.x + radius * std::sin(rad),
                                       center.y - radius * std::cos(rad)});
            }
            shape.setFillColor(fill);
            shape.setOutlineThickness(2.f);
            shape.setOutlineColor(sf::Color::White);
            target.draw(shape);

            sf::Text text(label, stationFont, 14);
            text.setFillColor(sf::Color::White);
            const sf::FloatRect b = text.getLocalBounds();
            text.setOrigin(b.left + b.width / 2.f, b.top + b.height / 2.f);
            const float mid = (startDeg + endDeg) / 2.f * pi / 180.f;
            text.setPosition(center.x + radius * 0.6f * std::sin(mid),
                             center.y - radius * 0.6f * std::cos(mid));
            target.draw(text);
        }
    }

    /*void fitMapToWindow(const sf::RenderTarget& target)
    {

    }*/

    BoardLayer::BoardLayer(const state::Board& board)
    : board(board), selectedStationId(-1), blackTicketEnabled(false)
    {
    }

    void BoardLayer::setBlackTicketEnabled(bool enabled)
    {
        blackTicketEnabled = enabled;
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

        loadTextureFromFile("trainSelection.png");
        loadTextureFromFile("taxiSelection.png");
        loadTextureFromFile("busSelection.png");

        sprites.emplace_back(*textures[1]);
        sprites.emplace_back(*textures[2]);
        sprites.emplace_back(*textures[3]);

        loadTextureFromFile("TrainStation.png");
        loadTextureFromFile("BusStation.png");
        loadTextureFromFile("TaxiStation.png");

        for (int i = 1; i <= 199; ++i) {
            const auto& station = board.getStation(i);
            const auto mask = station.getTransportMask();
            //cout<< "id " <<i << " " << board.getStation(i).getTransportMask() << endl;

            if (mask & state::Train){
                sprites.emplace_back(*textures[4]);

                //cout<< sprites.size() << endl;
                continue;
            }if (mask & state::Bus) {
                sprites.emplace_back(*textures[5]);

                cout<< sprites.size() << endl;
                continue;
            }
            sprites.emplace_back(*textures[6]);

            cout<< sprites.size() << endl;
        }
    }

    void BoardLayer::draw(sf::RenderTarget& target)
    {
        const int mapYoffset = 70;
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
            const auto& station = board.getStation(id);
            const auto position = station.getPosition();

            const float x = bounds.left + position.x * bounds.width;
            const float y = bounds.top + position.y * bounds.height;

            float spriteSize = 32.0f;
            sprites[3 + id].setScale(1,1);
            sprites[3 + id].setOrigin(spriteSize/2, spriteSize/2);
            sprites[3 + id].setPosition(x, y);
            target.draw(sprites[3 + id]);


            // Station circle
            /*sf::CircleShape point(RADIUS);
            point.setOrigin(RADIUS, RADIUS);
            point.setPosition(x, y);

            point.setFillColor(sf::Color::Red);
            point.setOutlineThickness(1.f);
            point.setOutlineColor(sf::Color::White);

           target.draw(point);*/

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

        if (showSelection)
        {
            const float buttonSize = 120.f;

            if (blackTicketEnabled)
            {
                // Roue à 4 parts : taxi, métro, bus, noir
                const float r = buttonSize / 2.f;
                drawSector(target, selectionPosition, r,   0.f,  90.f, sf::Color(200, 160, 0), "Taxi");
                drawSector(target, selectionPosition, r,  90.f, 180.f, sf::Color(180, 40, 40), "Metro");
                drawSector(target, selectionPosition, r, 180.f, 270.f, sf::Color(40, 140, 60), "Bus");
                drawSector(target, selectionPosition, r, 270.f, 360.f, sf::Color(30, 30, 30),  "Black");
            }
            else
            {
                for (int i = 0; i < 3; ++i)
                {
                    const sf::Vector2u textureSize = textures[i + 1]->getSize();
                    const float scale = buttonSize / std::max(textureSize.x, textureSize.y);

                    sprites[i + 1].setScale(scale, scale);
                    sprites[i + 1].setPosition(
                        selectionPosition.x - buttonSize / 2,
                        selectionPosition.y - buttonSize / 2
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
                const auto& station = board.getStation(id);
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

        const float sector = blackTicketEnabled ? 90.f : 120.f;
        const int maxIndex = blackTicketEnabled ? 3 : 2;

        hideSelection();

        // 0 = taxi, 1 = métro, 2 = bus, 3 = noir (seulement si la roue en a 4)
        return std::min(static_cast<int>(angle / sector), maxIndex);

    }
}