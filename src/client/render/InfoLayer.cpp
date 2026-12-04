#include "InfoLayer.h"
#include "engine/Rules.h"
#include <iostream>
#include <SFML/Graphics.hpp>

#include "state/MrX.h"

namespace render {
    
    namespace {
        constexpr float START_X = 35.f;
        constexpr float START_Y = 210.f;
        constexpr float PLAYER_SPACING = 110.f;
    }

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
            throw std::runtime_error("Failed to load taxiMove.png");

        textures.push_back(std::make_unique<sf::Texture>());
        if (!textures.back()->loadFromFile(RESOURCE_DIR "/move_bus.png"))
            throw std::runtime_error("Failed to load busMove.png");

        textures.push_back(std::make_unique<sf::Texture>());
        if (!textures.back()->loadFromFile(RESOURCE_DIR "/move_train.png"))
            throw std::runtime_error("Failed to load trainMove.png");

        textures.push_back(std::make_unique<sf::Texture>());
        if (!textures.back()->loadFromFile(RESOURCE_DIR "/move_black.png"))
            throw std::runtime_error("Failed to load blackMove.png");

        // Load ticket textures
        textures.push_back(std::make_unique<sf::Texture>());
        if (!textures.back()->loadFromFile(RESOURCE_DIR "/ticket_taxi.png"))
            throw std::runtime_error("Failed to load taxiTicket.png");

        textures.push_back(std::make_unique<sf::Texture>());
        if (!textures.back()->loadFromFile(RESOURCE_DIR "/ticket_bus.png"))
            throw std::runtime_error("Failed to load busTicket.png");

        textures.push_back(std::make_unique<sf::Texture>());
        if (!textures.back()->loadFromFile(RESOURCE_DIR "/ticket_train.png"))
            throw std::runtime_error("Failed to load trainTicket.png");

        textures.push_back(std::make_unique<sf::Texture>());
        if (!textures.back()->loadFromFile(RESOURCE_DIR "/ticket_black.png"))
            throw std::runtime_error("Failed to load blackTicket.png");

        textures.push_back(std::make_unique<sf::Texture>());
        if (!textures.back()->loadFromFile(RESOURCE_DIR "/ticket_double.png"))
            throw std::runtime_error("Failed to load doubleTicket.png");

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
            if (nbTicket != -1 && !(dynamic_cast<state::MrX*>(player) && i != state::Ticket::BlackTicket)) {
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

        // Position and draw the 24 history sprites
        const float spriteSize = 45.f;
        const float spriteSpacing = 15.f;

        for (int i = 0; i < 24; ++i)
        {
            const sf::Vector2u textureSize =
                sprites[i].getTexture()->getSize();

            const float scale =
                spriteSize /
                std::max(textureSize.x, textureSize.y);

            sprites[i].setScale(scale, scale);

            sprites[i].setPosition(
                windowSize.x +
                    (i - 24) * (spriteSize + spriteSpacing),
                windowSize.y - panelHeight +
                    (panelHeight - textureSize.y * scale) / 2.f
            );

            target.draw(sprites[i]);
        }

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

        const float ticketSpacing = 70.f;
        const float ticketSize = 30.f;

        std::size_t spriteIndex = 24;
        std::size_t textIndex = 0;

        float y = START_Y;

        for (auto* player : gameState.getPlayers())
        {
            if (!player)
                continue;
            const bool isCurrentPlayer =
            player == gameState.getCurrentPlayer();

            // Player card background
            sf::RectangleShape card({400.f, 95.f});

            card.setPosition(START_X - 15.f, y - 10.f);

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
            texts[textIndex].setPosition(START_X, y);
            target.draw(texts[textIndex]);

            ++textIndex;

            float x = START_X;

            for (int i = 0; i < 4; ++i)
            {
                if (i == state::Ticket::BlackTicket && !dynamic_cast<state::MrX*>(player))
                {
                    continue;
                }
                int nbTicket = player->getNbOfTickets(
                    static_cast<state::Ticket>(i)
                );

                if (nbTicket == -1 || (dynamic_cast<state::MrX*>(player) && i != state::Ticket::BlackTicket))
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

            if (dynamic_cast<state::MrX*>(player))
            {
                const sf::Vector2u textureSize =
                    sprites[spriteIndex].getTexture()->getSize();

                const float scale = ticketSize /
                    std::max(textureSize.x, textureSize.y);

                sprites[spriteIndex].setScale(scale, scale);
                sprites[spriteIndex].setPosition(x, y + 30.f);
                texts[textIndex].setPosition(x + 34.f, y + 32.f);

                target.draw(sprites[spriteIndex]);
                target.draw(texts[textIndex]);

                ++spriteIndex;
                ++textIndex;

            }

            y += PLAYER_SPACING;
        }

        auto* currentMrx = dynamic_cast<state::MrX*>(gameState.getCurrentPlayer());
        if (currentMrx)
        {
            const sf::FloatRect button = getDoubleMoveButtonRect();
            const bool inProgress = !doubleMoveMessage.empty();
            const bool enabled = inProgress || currentMrx->hasDoubleTicket();

            sf::RectangleShape box({400.f, 95.f});
            box.setPosition(button.left - 15.f, button.top - 58.f);
            box.setFillColor(sf::Color(35, 52, 73));
            box.setOutlineThickness(1.5f);
            box.setOutlineColor(sf::Color(244, 197, 66));
            target.draw(box);

            sf::Text boxTitle("DOUBLE MOVE", font, 18);
            boxTitle.setStyle(sf::Text::Bold);
            boxTitle.setFillColor(sf::Color(241, 245, 249));
            boxTitle.setPosition(button.left, button.top - 54.f);
            target.draw(boxTitle);

            sf::Text message(doubleMoveMessage, font, 15);
            message.setFillColor(sf::Color::Yellow);
            message.setPosition(button.left, button.top - 30.f);
            target.draw(message);

            sf::RectangleShape buttonShape({button.width, button.height});
            buttonShape.setPosition(button.left, button.top);
            buttonShape.setFillColor(enabled ? sf::Color(244, 197, 66) : sf::Color(70, 80, 92));
            target.draw(buttonShape);

            sf::Text buttonText(inProgress ? "Cancel" : "Use double move", font, 18);
            buttonText.setFillColor(enabled ? sf::Color::Black : sf::Color(150, 150, 150));
            buttonText.setPosition(button.left + 10.f, button.top + 6.f);
            target.draw(buttonText);
        }
        // Mister X revelation notification
        for (auto* player : gameState.getPlayers())
        {
            auto* mrx = dynamic_cast<state::MrX*>(player);

            if (!mrx)
                continue;

            if (engine::Rules::isRevealTurn(gameState.getTurn()) &&
                mrx->getLastKnownStationId() != state::MrX::NEVER_SEEN &&
                gameState.getCurrentPlayer() != mrx)
            {
                const float notificationX = START_X - 15.f;
                const float notificationY = y + 5.f;

                // Notification background
                sf::RectangleShape revealPanel({380.f, 115.f});

                revealPanel.setPosition(notificationX, notificationY);
                revealPanel.setFillColor(sf::Color(35, 52, 73));
                revealPanel.setOutlineColor(sf::Color(244, 197, 66));
                revealPanel.setOutlineThickness(2.f);

                target.draw(revealPanel);

                // Notification title
                sf::Text revealTitle("MISTER X REVEALED!", font, 23);

                revealTitle.setStyle(sf::Text::Bold);
                revealTitle.setFillColor(sf::Color(244, 197, 66));
                revealTitle.setPosition(
                    notificationX + 15.f,
                    notificationY + 10.f
                );

                target.draw(revealTitle);

                // Last known station
                sf::Text stationText(
                    "Last known station: " +
                    std::to_string(mrx->getLastKnownStationId()),
                    font,
                    20
                );

                stationText.setStyle(sf::Text::Bold);
                stationText.setFillColor(sf::Color::White);
                stationText.setPosition(
                    notificationX + 15.f,
                    notificationY + 48.f
                );

                target.draw(stationText);
            }

            break;
        }
    }
    void InfoLayer::updateHistory()
    {
        std::vector<std::pair<int, state::Ticket>> history;

        for (auto* player : gameState.getPlayers())
        {
            if (auto* mrx = dynamic_cast<state::MrX*>(player))
            {
                history = mrx->getHistory();
                break;
            }
        }

        for (std::size_t i = 0; i < 24; ++i)
        {
            std::size_t textureIndex = 0;

            if (i < history.size())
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

            if (sprites[i].getTexture() !=
                textures[textureIndex].get())
            {
                sprites[i].setTexture(
                    *textures[textureIndex], true
                );
            }
        }
    }
    void InfoLayer::update()
    {
        // Make sure init() has loaded the textures
        if (textures.size() < 10 || sprites.size() < 24)
            return;

        updateHistory();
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

                if (nbTicket != -1 && !(dynamic_cast<state::MrX*>(player) && i != state::Ticket::BlackTicket))
                {
                    sprites.emplace_back(*textures[5 + i]);

                    texts.emplace_back(std::to_string(nbTicket), font, 20);
                    texts.back().setStyle(sf::Text::Bold);
                    texts.back().setFillColor(sf::Color(241, 245, 249));
                }
            }

            if (auto* mrx = dynamic_cast<state::MrX*>(player))
            {
                sprites.emplace_back(*textures[9]);   // ticket_double.png
                texts.emplace_back(std::to_string(mrx->getNbDoubleTicket()), font, 20);
                texts.back().setStyle(sf::Text::Bold);
                texts.back().setFillColor(sf::Color(241, 245, 249));
            }
        }
    }

    /*void InfoLayer::hideSelection()
    {
        showSelection = false;
    }*/

    void InfoLayer::setDoubleMoveMessage(std::string message) { doubleMoveMessage = message; }

    sf::FloatRect InfoLayer::getDoubleMoveButtonRect() const
    {
        int nbPlayers = 0;
        for (auto* p : gameState.getPlayers())
            if (p) ++nbPlayers;
        const float boxTop = START_Y + nbPlayers * PLAYER_SPACING - 10.f;
        return sf::FloatRect(START_X, boxTop + 48.f, 370.f, 36.f);
    }

    bool InfoLayer::isDoubleMoveButtonClicked(sf::Vector2f position) const
    {
        auto* mrx = dynamic_cast<state::MrX*>(gameState.getCurrentPlayer());
        if (!mrx)
            return false;
        // Plus de double ticket : le bouton ne sert que s'il faut annuler un coup double en cours
        if (doubleMoveMessage.empty() && !mrx->hasDoubleTicket())
            return false;
        return getDoubleMoveButtonRect().contains(position);
    }
}
