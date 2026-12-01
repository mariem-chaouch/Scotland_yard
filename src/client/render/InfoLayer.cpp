#include "InfoLayer.h"

#include <iostream>
#include <SFML/Graphics.hpp>

#include "state/MrX.h"

namespace render {

    InfoLayer::InfoLayer(const state::GameState& gameState):gameState(gameState){}

    static sf::Font font;

    void InfoLayer::init()
    {
        // Load moves textures
        textures.push_back(std::make_unique<sf::Texture>());
        if (!textures.back()->loadFromFile(RESOURCE_DIR "/move_none.png"))
            throw std::runtime_error("Failed to load emptyMove.png");

        textures.push_back(std::make_unique<sf::Texture>());
        if (!textures.back()->loadFromFile(RESOURCE_DIR "/move_taxi.png"))
            throw std::runtime_error("Failed to load busMove.png");

        textures.push_back(std::make_unique<sf::Texture>());
        if (!textures.back()->loadFromFile(RESOURCE_DIR "/move_bus.png"))
            throw std::runtime_error("Failed to load busMove.png");

        textures.push_back(std::make_unique<sf::Texture>());
        if (!textures.back()->loadFromFile(RESOURCE_DIR "/move_train.png"))
            throw std::runtime_error("Failed to load busMove.png");

        textures.push_back(std::make_unique<sf::Texture>());
        if (!textures.back()->loadFromFile(RESOURCE_DIR "/move_black.png"))
            throw std::runtime_error("Failed to load busMove.png");

        // Load ticket textures
        textures.push_back(std::make_unique<sf::Texture>());
        if (!textures.back()->loadFromFile(RESOURCE_DIR "/ticket_taxi.png"))
            throw std::runtime_error("Failed to load busMove.png");

        textures.push_back(std::make_unique<sf::Texture>());
        if (!textures.back()->loadFromFile(RESOURCE_DIR "/ticket_bus.png"))
            throw std::runtime_error("Failed to load busMove.png");

        textures.push_back(std::make_unique<sf::Texture>());
        if (!textures.back()->loadFromFile(RESOURCE_DIR "/ticket_train.png"))
            throw std::runtime_error("Failed to load busMove.png");

        textures.push_back(std::make_unique<sf::Texture>());
        if (!textures.back()->loadFromFile(RESOURCE_DIR "/ticket_black.png"))
            throw std::runtime_error("Failed to load busMove.png");

        // Create 24 emptyMove sprites
        for (int i = 0; i < 24; ++i)
        {
            sprites.emplace_back(*textures[0]);
        }

        if (!font.loadFromFile(RESOURCE_DIR "/arial.ttf"))
            throw std::runtime_error("Failed to load font");
        /*
        state::Player* currentplayer = gameState.getCurrentPlayer();
        for (int i = 0; i < 4; ++i)
        {
            int nbTicket = currentplayer->getNbOfTickets(static_cast<state::Ticket>(i));
            if (nbTicket != -1) {
                //Ticket counters
                sprites.emplace_back(*textures[5+i]);
                texts.emplace_back(std::to_string(nbTicket), font, 22);
                texts.back().setFillColor(sf::Color::White);
            }
        }*/
        update();
    }

    void InfoLayer::draw(sf::RenderTarget& target)
    {
        const sf::Vector2u windowSize = target.getSize();

        const float panelHeight = 70.f;
        const float panelWidth = static_cast<float>(windowSize.x);

        sf::RectangleShape panel({panelWidth, panelHeight});

        panel.setFillColor(sf::Color(0, 0, 0));
        panel.setOutlineColor(sf::Color::Black);
        panel.setOutlineThickness(2.f);

        panel.setPosition(
            (windowSize.x - panelWidth) / 2.f,
            windowSize.y - panelHeight
        );
        target.draw(panel);

        // Position the 24 ticket sprites
        const float spriteSize = 45.f;
        const float spriteSpacing = 15.f;

        /*std::vector<std::pair<int, state::Ticket>> history;
        for (auto * player: gameState.getPlayers())
        {
            if (auto* mrX = dynamic_cast<state::MrX*>(player))
            {
                history = mrX->getHistory();
                break;
            }
        }*/
        // Temporary history for rendering tests
        static const std::vector<std::pair<int, state::Ticket>> history = {
            {15, state::Ticket::TaxiTicket},
            {23, state::Ticket::BusTicket},
            {45, state::Ticket::TrainTicket},
            {67, state::Ticket::BlackTicket},
            {89, state::Ticket::TaxiTicket},
            {102, state::Ticket::BusTicket},
            {120, state::Ticket::BlackTicket},
            {145, state::Ticket::TrainTicket}
        };
        for (int i = 0; i < 24; ++i)
        {
            std::size_t textureIndex = 0;

            if (static_cast<std::size_t>(i) < history.size())
            {
                switch (history[i].second)
                {
                case state::Ticket::TaxiTicket:
                    textureIndex = 1;
                    break;

                case state::Ticket::BusTicket:
                    textureIndex = 2;
                    break;

                case state::Ticket::TrainTicket:
                    textureIndex = 3;
                    break;

                case state::Ticket::BlackTicket:
                    textureIndex = 4;
                    break;
                }
            }
            // Update the texture only if it has changed
            if (sprites[i].getTexture() != textures[textureIndex].get())
            {
                sprites[i].setTexture(*textures[textureIndex], true);
            }
            const sf::Vector2u textureSize = sprites[i].getTexture()->getSize();

            const float scale = spriteSize / std::max(textureSize.x, textureSize.y);

            sprites[i].setScale(scale, scale);

            sprites[i].setPosition( windowSize.x + (i - 24) * (spriteSize + spriteSpacing),
                windowSize.y - panelHeight +
                    (panelHeight - textureSize.y * scale) / 2.f
            );

            target.draw(sprites[i]);
        }
        /*
        const float startX = 30.f;
        const float startY = 30.f;
        const float spacing = 55.f;


        for (std::size_t i = 0; i < texts.size(); ++i)
        {
            const sf::Vector2u textureSize = textures[i + 1]->getSize();

            const float scale = spriteSize / std::max(textureSize.x, textureSize.y);

            sprites[24 + i].setScale(scale, scale);

            sprites[24 + i].setPosition(
                startX,
                startY + i * spacing
            );
            texts[i].setPosition(
                startX + 55.f,
                startY + 10 + i * spacing
            );
            target.draw(sprites[24 + i]);
            target.draw(texts[i]);
        }*/
        // Current round panel
        sf::RectangleShape turnPanel({300.f, 100.f});

        turnPanel.setPosition(20.f, 20.f);
        turnPanel.setFillColor(sf::Color(18, 36, 56));
        turnPanel.setOutlineThickness(1.5f);
        turnPanel.setOutlineColor(sf::Color(244, 197, 66));

        target.draw(turnPanel);

        // Round number
        sf::Text turnText(
            "ROUND " + std::to_string(gameState.getTurn()),
            font,
            28
        );

        turnText.setStyle(sf::Text::Bold);
        turnText.setFillColor(sf::Color(244, 197, 66));
        turnText.setPosition(35.f, 30.f);

        target.draw(turnText);

        // Current player
        auto* currentPlayer = gameState.getCurrentPlayer();

        std::string playerName = "None";

        if (currentPlayer)
        {
            if (dynamic_cast<state::MrX*>(currentPlayer))
                playerName = "Mr X";
            else
                playerName = "Detective " + currentPlayer->getColor();
        }

        sf::Text currentPlayerText(
            "Current player: " + playerName,
            font,
            18
        );

        currentPlayerText.setFillColor(sf::Color(241, 245, 249));
        currentPlayerText.setPosition(35.f, 78.f);

        target.draw(currentPlayerText);
        // Players' ticket display
        sf::Text title("PLAYERS & TICKETS", font, 24);

        title.setStyle(sf::Text::Bold);
        title.setFillColor(sf::Color(241, 245, 249));
        title.setPosition(20.f, 140.f);

        target.draw(title);

        sf::RectangleShape separator({300.f, 2.f});

        separator.setPosition(20.f, 178.f);
        separator.setFillColor(sf::Color(48, 70, 92));

        target.draw(separator);
        const float startX = 35.f;
        const float startY = 210.f;

        const float playerSpacing = 110.f;
        const float ticketSpacing = 70.f;
        const float ticketSize = 30.f;

        std::size_t spriteIndex = 24;
        std::size_t textIndex = 0;

        float y = startY;

        for (auto* player : gameState.getPlayers())
        {
            if (!player)
                continue;
            const bool isCurrentPlayer =
            player == gameState.getCurrentPlayer();

            // Player card background
            sf::RectangleShape card({300.f, 95.f});

            card.setPosition(startX - 15.f, y - 10.f);

            card.setFillColor(
                isCurrentPlayer
                    ? sf::Color(35, 52, 73)
                    : sf::Color(18, 36, 56)
            );

            card.setOutlineThickness(1.5f);

            card.setOutlineColor(
                isCurrentPlayer
                    ? sf::Color(244, 197, 66)
                    : sf::Color(48, 70, 92)
            );

            target.draw(card);

            // Draw player name
            texts[textIndex].setPosition(startX, y);
            target.draw(texts[textIndex]);

            ++textIndex;

            float x = startX;

            for (int i = 0; i < 4; ++i)
            {
                if (i == state::Ticket::BlackTicket && !dynamic_cast<state::MrX*>(player))
                {
                    continue;
                }
                int nbTicket = player->getNbOfTickets(
                    static_cast<state::Ticket>(i)
                );

                if (nbTicket == -1)
                    continue;

                // Get ticket texture size
                const sf::Vector2u textureSize =
                    sprites[spriteIndex].getTexture()->getSize();

                const float scale = ticketSize /
                    std::max(textureSize.x, textureSize.y);

                // Position ticket sprite
                sprites[spriteIndex].setScale(scale, scale);

                sprites[spriteIndex].setPosition(
                    x,
                    y + 30.f
                );

                // Position ticket counter
                texts[textIndex].setPosition(
                    x + 34.f,
                    y + 32.f
                    );

                target.draw(sprites[spriteIndex]);
                target.draw(texts[textIndex]);

                ++spriteIndex;
                ++textIndex;

                x += ticketSpacing;
            }

            y += playerSpacing;
        }

    }
    void InfoLayer::update()
    {
        // Make sure init() has loaded the textures
        if (textures.size() < 9 || sprites.size() < 24)
            return;

        // Keep Mr X's 24 history sprites
        sprites.resize(24);

        // Remove old texts
        texts.clear();

        for (auto* player : gameState.getPlayers())
        {
            if (!player)
                continue;

            // Player name
            std::string name;

            if (dynamic_cast<state::MrX*>(player))
                name = "Mr X";
            else
                name = "Detective " + player->getColor();

            // Highlight the current player
            bool isCurrentPlayer =
                player == gameState.getCurrentPlayer();

            if (isCurrentPlayer)
                name = "> " + name;

            texts.emplace_back(name, font, 20);
            texts.back().setStyle(sf::Text::Bold);
            texts.back().setFillColor(isCurrentPlayer ? sf::Color::Yellow: sf::Color::White);
            // Player tickets
            for (int i = 0; i < 4; ++i)
            {
                if (i == state::Ticket::BlackTicket && !dynamic_cast<state::MrX*>(player))
                {
                    continue;
                }
                int nbTicket = player->getNbOfTickets(
                    static_cast<state::Ticket>(i)
                );

                if (nbTicket != -1)
                {
                    sprites.emplace_back(*textures[5 + i]);

                    texts.emplace_back(std::to_string(nbTicket), font, 20);
                    texts.back().setStyle(sf::Text::Bold);
                    texts.back().setFillColor(sf::Color(241, 245, 249));
                }
            }
        }
    }

    /*void InfoLayer::hideSelection()
    {
        showSelection = false;
    }*/
}
