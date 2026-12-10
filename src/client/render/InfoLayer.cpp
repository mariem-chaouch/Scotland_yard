#include "InfoLayer.h"

#include <iostream>
#include <SFML/Graphics.hpp>

#include "state/MrX.h"

namespace render {

    constexpr int NB_HISTORY_SLOTS = 24;
    constexpr float HISTORY_PANEL_HEIGHT = 70.f;
    constexpr float HISTORY_SLOTS_SPACING= 15.f;

    constexpr float INFO_START_X = 20.f;
    constexpr float INFO_START_Y = 190.f;
    constexpr float INFO_PADDING = 15.f;
    constexpr float TICKET_SPACING_X = 35.f;
    constexpr float TICKET_OFFSET_Y = 65.f;
    constexpr float TICKET_COUNT_OFFSET_X = 50.f;
    constexpr float PLAYER_SPACING = 110.f;
    const sf::Vector2f CARD_SIZE = {350.f, 100.f};
    constexpr float BUTTON_WIDTH = 30.f;

    const auto HIGHLIGHT_COLOR = sf::Color(244, 197, 66);
    const auto REGULAR_OUTLINE_COLOR = sf::Color(48, 70, 92);
    const auto HIGHLIGHT_FILL_COLOR = sf::Color(35, 52, 73);
    const auto REGULAR_FILL_COLOR = sf::Color(18, 36, 56);



    InfoLayer::InfoLayer(const state::GameState& gameState):gameState(gameState){}

    template <typename T>
    void setOriginToCenter(T& object , bool centerX = true, bool centerY = true)
    {
        sf::FloatRect bounds = object.getLocalBounds();
        object.setOrigin(
            centerX?bounds.left + bounds.width / 2.f:0,
            centerY?bounds.top + bounds.height / 2.f:0
        );
    }

    static sf::Font font;

    void InfoLayer::init()
    {
        // Load moves textures
        loadTextureFromFile("move_none.png");
        loadTextureFromFile("move_taxi.png");
        loadTextureFromFile("move_bus.png");
        loadTextureFromFile("move_train.png");
        loadTextureFromFile("move_black.png");

        // Load ticket textures
        loadTextureFromFile("ticket_taxi.png");
        loadTextureFromFile("ticket_bus.png");
        loadTextureFromFile("ticket_train.png");
        loadTextureFromFile("ticket_black.png");
        loadTextureFromFile("ticket_double.png");

        // Create 24 emptyMove sprites
        for (int i = 0; i < NB_HISTORY_SLOTS; ++i)
        {
            sprites.emplace_back(*textures[0]);
        }

        if (!font.loadFromFile(RESOURCE_DIR "/arial.ttf"))
            throw std::runtime_error("Failed to load font");

        for (auto* player : gameState.getPlayers()) {
            if (!player)
                continue;

            const bool isMrX = dynamic_cast<state::MrX*>(player);

            for (int i = 0; i < 4; ++i) {
                if (isMrX && i != state::Ticket::BlackTicket)
                    continue;

                if (!isMrX && i == state::Ticket::BlackTicket)
                    continue;

                sprites.emplace_back(*textures[5 + i]);
                std::cout << "added" << i << std::endl;
            }

            if (isMrX)
                sprites.emplace_back(*textures[9]);
        }

        //update();
    }

    void InfoLayer::drawHistory(sf::RenderTarget& target) {
        const sf::Vector2u windowSize = target.getSize();

        const float panelWidth = static_cast<float>(windowSize.x);

        sf::RectangleShape panel({panelWidth, HISTORY_PANEL_HEIGHT});

        panel.setFillColor(sf::Color::Black);

        panel.setPosition(
            (windowSize.x - panelWidth) / 2.f,
            windowSize.y - HISTORY_PANEL_HEIGHT
        );
        target.draw(panel);

        // Position the 24 ticket sprites
        // Carnet de Mister X : son vrai historique
        std::vector<std::pair<int, state::Ticket>> history;
        for (auto* player : gameState.getPlayers())
        {
            if (auto* mrX = dynamic_cast<state::MrX*>(player))
            {
                history = mrX->getHistory();
                break;
            }
        }

        for (int i = 0; i < NB_HISTORY_SLOTS; ++i)
        {
            std::size_t textureIndex = 0;

            if (static_cast<std::size_t>(i) < history.size())
                textureIndex = history[i].second + 1;

            // Update the texture only if it has changed
            if (sprites[i].getTexture() != textures[textureIndex].get())
                sprites[i].setTexture(*textures[textureIndex], true);

            const sf::Vector2u textureSize = sprites[i].getTexture()->getSize();

            sprites[i].setPosition( windowSize.x + (i - NB_HISTORY_SLOTS) * (textureSize.x + HISTORY_SLOTS_SPACING),
                windowSize.y - (HISTORY_PANEL_HEIGHT + textureSize.y) / 2.f
            );

            target.draw(sprites[i]);
        }
    }


    void InfoLayer::drawRoundInfo(sf::RenderTarget &target) {
        // Current round panel
        sf::RectangleShape turnPanel(CARD_SIZE);

        turnPanel.setPosition(20.f, 20.f);
        turnPanel.setFillColor(REGULAR_FILL_COLOR);
        turnPanel.setOutlineThickness(1.5f);
        turnPanel.setOutlineColor(HIGHLIGHT_COLOR);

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

        std::string playerName = currentPlayer
                ? currentPlayer->getDisplayName()
                : "None";

        sf::Text currentPlayerText("Current player: " + playerName,font,18);
        currentPlayerText.setFillColor(sf::Color(241, 245, 249));
        currentPlayerText.setPosition(35.f, 78.f);
        target.draw(currentPlayerText);
    }

    void InfoLayer::setMoveMessage(std::string message) {
        moveMessage = message;
    }

    void InfoLayer::drawMoveMessage(sf::RenderTarget &target) {
        if (moveMessage.empty())
            return;

        int nbPlayers = 0;
        for (auto* p : gameState.getPlayers())
            if (p) ++nbPlayers;

        // Sous la carte double move (y = INFO_START_Y + nbPlayers * PLAYER_SPACING)
        const float x = INFO_START_X;
        const float y = INFO_START_Y + nbPlayers * PLAYER_SPACING + CARD_SIZE.y + 10.f;

        sf::RectangleShape box({CARD_SIZE.x, 70.f});
        box.setPosition(x, y);
        box.setFillColor(sf::Color(60, 20, 20));
        box.setOutlineThickness(1.5f);
        box.setOutlineColor(sf::Color(220, 70, 70));
        target.draw(box);

        sf::Text title("INVALID MOVE", font, 16);
        title.setStyle(sf::Text::Bold);
        title.setFillColor(sf::Color(255, 120, 120));
        title.setPosition(x + INFO_PADDING, y + 6.f);
        target.draw(title);

        sf::Text msg(moveMessage, font, 15);
        msg.setFillColor(sf::Color::White);
        msg.setPosition(x + INFO_PADDING, y + 34.f);
        target.draw(msg);
    }


    void InfoLayer::drawPlayersInfo(sf::RenderTarget& target) {
        // update() clears this cache after a state notification. Rebuild only
        // when invalidated; otherwise reuse the already prepared text objects.
        const bool rebuildTextCache = texts.empty();
        std::size_t textIndex = 0;
        // Players' ticket display
        sf::Text title("PLAYERS & TICKETS", font, 24);
        title.setStyle(sf::Text::Bold);
        title.setFillColor(sf::Color::White);
        title.setPosition(INFO_START_X, 140.f);
        target.draw(title);

        std::size_t spriteIndex = 24;

        float y = INFO_START_Y;

        for (auto* player : gameState.getPlayers())
        {
            if (!player)
                continue;
            const bool isCurrentPlayer =
            player == gameState.getCurrentPlayer();

            // Player card background
            sf::RectangleShape card(CARD_SIZE);

            card.setPosition(INFO_START_X, y);

            card.setFillColor(
                isCurrentPlayer
                    ? HIGHLIGHT_FILL_COLOR
                    : REGULAR_FILL_COLOR
            );

            card.setOutlineThickness(1.5f);

            card.setOutlineColor(
                isCurrentPlayer
                    ? HIGHLIGHT_COLOR
                    : REGULAR_OUTLINE_COLOR
            );

            target.draw(card);

            // Draw player name
            std::string playerName = player->getDisplayName();

            if (isCurrentPlayer)
                playerName = "> " + playerName;

            if (rebuildTextCache) {
                texts.emplace_back(playerName, font, 20);
                texts.back().setStyle(sf::Text::Bold);
                texts.back().setFillColor(isCurrentPlayer ? sf::Color::Yellow: sf::Color::White);
                texts.back().setPosition(INFO_START_X + INFO_PADDING, y + INFO_PADDING);
            }
            target.draw(texts[textIndex++]);

            float x = INFO_START_X + INFO_PADDING;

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

                if (rebuildTextCache) {
                    texts.emplace_back(std::to_string(nbTicket), font, 20);
                    texts.back().setStyle(sf::Text::Bold);
                    texts.back().setFillColor(sf::Color(241, 245, 249));
                }

                setOriginToCenter(sprites[spriteIndex], false);
                sprites[spriteIndex].setPosition(
                    x,
                    y + TICKET_OFFSET_Y
                );

                // Position ticket counter
                if (rebuildTextCache) {
                    setOriginToCenter(texts.back(),false);
                    texts.back().setPosition(x + TICKET_COUNT_OFFSET_X,
                                             y + TICKET_OFFSET_Y);
                }

                target.draw(sprites[spriteIndex]);
                target.draw(texts[textIndex++]);

                x += sprites[spriteIndex].getTexture()->getSize().x + TICKET_SPACING_X;

                ++spriteIndex;
                //++textIndex;

            }

            if (auto* mrx = dynamic_cast<state::MrX*>(player))
            {
                if (rebuildTextCache) {
                    texts.emplace_back(std::to_string(mrx->getNbDoubleTicket()), font, 20);
                    texts.back().setStyle(sf::Text::Bold);
                    texts.back().setFillColor(sf::Color(241, 245, 249));
                }

                setOriginToCenter(sprites[spriteIndex], false);
                sprites[spriteIndex].setPosition(x, y + TICKET_OFFSET_Y);

                if (rebuildTextCache) {
                    setOriginToCenter(texts.back(),false);
                    texts.back().setPosition(x + TICKET_COUNT_OFFSET_X, y + TICKET_OFFSET_Y);
                }

                target.draw(sprites[spriteIndex]);
                target.draw(texts[textIndex++]);

                ++spriteIndex;
                //++textIndex;

            }

            y += PLAYER_SPACING;
        }
    }
    void InfoLayer::drawDoubleMove(sf::RenderTarget& target) {

        auto* currentPlayer = gameState.getCurrentPlayer();
        if (auto* MrX = dynamic_cast<state::MrX*>(currentPlayer)) {

            int nbPlayers = 0;
            for (auto* p : gameState.getPlayers())
                if (p) ++nbPlayers;
            const float start_x = INFO_START_X;
            const float start_y = INFO_START_Y + nbPlayers * PLAYER_SPACING;

            const bool inProgress = !doubleMoveMessage.empty();
            const bool enabled = inProgress || MrX->hasDoubleTicket();

            sf::RectangleShape box(CARD_SIZE);
            box.setPosition(start_x, start_y);
            box.setFillColor(HIGHLIGHT_FILL_COLOR);
            box.setOutlineThickness(1.5f);
            box.setOutlineColor(HIGHLIGHT_COLOR);
            target.draw(box);

            sf::Text boxTitle("DOUBLE MOVE", font, 18);
            boxTitle.setStyle(sf::Text::Bold);
            boxTitle.setFillColor(sf::Color::White);
            boxTitle.setPosition(start_x + INFO_PADDING, start_y + INFO_PADDING);
            target.draw(boxTitle);

            sf::Text message(doubleMoveMessage, font, 15);
            setOriginToCenter(message,false);
            message.setPosition(start_x + INFO_PADDING, start_y + CARD_SIZE.y - BUTTON_WIDTH * 1.5f);
            message.setFillColor(sf::Color::Yellow);
            target.draw(message);

            sf::RectangleShape buttonShape({CARD_SIZE.x, BUTTON_WIDTH});
            setOriginToCenter(buttonShape, false);
            buttonShape.setPosition(start_x, start_y + CARD_SIZE.y - BUTTON_WIDTH / 2);
            buttonShape.setFillColor(enabled ? HIGHLIGHT_COLOR : sf::Color(70, 80, 92));
            target.draw(buttonShape);

            sf::Text buttonText(inProgress ? "Cancel" : "Use double move", font, 18);
            setOriginToCenter(buttonText,false);
            buttonText.setFillColor(enabled ? sf::Color::Black : HIGHLIGHT_COLOR);
            buttonText.setPosition(start_x + INFO_PADDING, start_y + CARD_SIZE.y - BUTTON_WIDTH / 2);
            target.draw(buttonText);
        }
    }

    void InfoLayer::draw(sf::RenderTarget& target)
    {
        drawRoundInfo(target);
        drawPlayersInfo(target);
        drawDoubleMove(target);
        drawMoveMessage(target);
        drawHistory(target);
    }
    void InfoLayer::update()
    {
        // drawPlayersInfo() rebuilds labels and ticket counts from GameState.
        // Drop the previous text snapshot as soon as the state changes.
        texts.clear();
    }

    void InfoLayer::setDoubleMoveMessage(std::string message) { doubleMoveMessage = message; }

    bool InfoLayer::isDoubleMoveButtonClicked(sf::Vector2f position) const
    {
        auto* mrx = dynamic_cast<state::MrX*>(gameState.getCurrentPlayer());
        if (!mrx)
            return false;

        // Plus de double ticket : le bouton ne sert que s'il faut annuler un coup double en cours
        if (doubleMoveMessage.empty() && !mrx->hasDoubleTicket())
            return false;

        int nbPlayers = 0;
        for (auto* p : gameState.getPlayers())
            if (p) ++nbPlayers;
        const float left = INFO_START_X;
        const float top = INFO_START_Y + nbPlayers * PLAYER_SPACING + CARD_SIZE.y - BUTTON_WIDTH;
        auto button_bounds =  sf::FloatRect(left, top, CARD_SIZE.x, BUTTON_WIDTH);

        return button_bounds.contains(position);
    }
}
