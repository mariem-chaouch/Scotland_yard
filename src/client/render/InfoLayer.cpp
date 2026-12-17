#include "InfoLayer.h"

#include <iostream>
#include <SFML/Graphics.hpp>

#include "engine/Rules.h"
#include "state/MrX.h"

namespace render {
    namespace {
        sf::Font font;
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
        constexpr float BUTTON_HEIGHT = 30.f;

        constexpr int FIRST_TICKET_TEXTURE = 5;    // taxi, puis bus, métro, black
        constexpr int DOUBLE_TICKET_TEXTURE = 9;

        const auto HIGHLIGHT_COLOR = sf::Color(244, 197, 66);
        const auto REGULAR_OUTLINE_COLOR = sf::Color(48, 70, 92);
        const auto HIGHLIGHT_FILL_COLOR = sf::Color(35, 52, 73);
        const auto REGULAR_FILL_COLOR = sf::Color(18, 36, 56);

        template <typename T>
        void setOriginToCenter(T& object , bool centerX = true, bool centerY = true)
        {
            sf::FloatRect bounds = object.getLocalBounds();
            object.setOrigin(
                centerX?bounds.left + bounds.width / 2.f:0,
                centerY?bounds.top + bounds.height / 2.f:0
            );
        }

        // Encadre une case du carnet : tour d'apparition ou dernière case (victoire de Mister X)
        void drawHistoryMarker(sf::RenderTarget& target, const sf::Sprite& slot, int index)
        {
            const bool isLastSlot = (index == NB_HISTORY_SLOTS - 1);
            if (!isLastSlot && !engine::Rules::isRevealTurn(index + 1))
                return;                                     // case ordinaire : aucun repère

            const sf::Color color = isLastSlot ? sf::Color(60, 220, 110) : HIGHLIGHT_COLOR;
            const sf::FloatRect bounds = slot.getGlobalBounds();

            sf::RectangleShape frame({bounds.width, bounds.height});
            frame.setPosition(bounds.left, bounds.top);
            frame.setFillColor(sf::Color::Transparent);
            frame.setOutlineThickness(3.f);
            frame.setOutlineColor(color);
            target.draw(frame);

            sf::Text label(isLastSlot ? "X WINS" : "SEEN", font, 10);
            label.setStyle(sf::Text::Bold);
            label.setFillColor(color);
            setOriginToCenter(label, true, false);
            label.setPosition(bounds.left + bounds.width / 2.f, bounds.top + bounds.height + 2.f);
            target.draw(label);
        }

        // Dessine un ticket et le nombre restant à sa droite
        void drawTicket(sf::RenderTarget& target, sf::Sprite& sprite, int count, float x, float y)
        {
            setOriginToCenter(sprite, false);
            sprite.setPosition(x, y);
            target.draw(sprite);

            sf::Text text(std::to_string(count), font, 20);
            text.setStyle(sf::Text::Bold);
            text.setFillColor(sf::Color(241, 245, 249));
            setOriginToCenter(text, false);
            text.setPosition(x + TICKET_COUNT_OFFSET_X, y);
            target.draw(text);
        }

        // Ordonnée de la carte "double move", placée sous les cartes des joueurs
        float doubleMoveCardTop(const state::GameState& game)
        {
            float y = INFO_START_Y;
            for (auto* player : game.getPlayers())
                if (player) y += PLAYER_SPACING;
            return y;
        }

        // Zone du bouton, en bas de la carte : sert au dessin et au clic
        sf::FloatRect doubleMoveButtonBounds(const state::GameState& game)
        {
            return {INFO_START_X, doubleMoveCardTop(game) + CARD_SIZE.y - BUTTON_HEIGHT,
                    CARD_SIZE.x, BUTTON_HEIGHT};
        }
    }



    InfoLayer::InfoLayer(const state::GameState& gameState):Layer(gameState)
    {

    }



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

                sprites.emplace_back(*textures[FIRST_TICKET_TEXTURE + i]);
            }

            if (isMrX) {
                sprites.emplace_back(*textures[DOUBLE_TICKET_TEXTURE]);
            }
        }
    }

    void InfoLayer::drawHistory(sf::RenderTarget& target) {
        const sf::Vector2u windowSize = target.getSize();

        const auto panelWidth = static_cast<float>(windowSize.x);

        sf::RectangleShape panel({panelWidth, HISTORY_PANEL_HEIGHT});

        panel.setFillColor(sf::Color::Black);

        panel.setPosition(
            (windowSize.x - panelWidth) / 2.f,
            windowSize.y - HISTORY_PANEL_HEIGHT
        );
        target.draw(panel);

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
            drawHistoryMarker(target, sprites[i], i);
        }
    }


    void InfoLayer::drawRoundInfo(sf::RenderTarget &target) const{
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

    void InfoLayer::setMoveMessage(const std::string& message) {
        moveMessage = message;
    }

    void InfoLayer::drawMoveMessage(sf::RenderTarget &target) const{
        if (moveMessage.empty()) {
            return;
        }

        // Sous la carte double move
        constexpr float x = INFO_START_X;
        const float y = doubleMoveCardTop(gameState) + CARD_SIZE.y + 10.f;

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
        // Players' ticket display
        sf::Text title("PLAYERS & TICKETS", font, 24);
        title.setStyle(sf::Text::Bold);
        title.setFillColor(sf::Color::White);
        title.setPosition(INFO_START_X, 140.f);
        target.draw(title);

        std::size_t spriteIndex = NB_HISTORY_SLOTS;

        float y = INFO_START_Y;

        for (auto* player : gameState.getPlayers())
        {
            if (!player) {
                continue;
            }
            const bool isCurrentPlayer = (player == gameState.getCurrentPlayer());

            // Player card background
            sf::RectangleShape card(CARD_SIZE);

            card.setPosition(INFO_START_X, y);

            card.setFillColor(isCurrentPlayer? HIGHLIGHT_FILL_COLOR: REGULAR_FILL_COLOR);

            card.setOutlineThickness(1.5f);

            card.setOutlineColor(isCurrentPlayer? HIGHLIGHT_COLOR: REGULAR_OUTLINE_COLOR);

            target.draw(card);

            // Draw player name
            std::string playerName = player->getDisplayName();

            if (isCurrentPlayer) {
                playerName = "> " + playerName;
            }

            sf::Text name(playerName, font, 20);
            name.setStyle(sf::Text::Bold);
            name.setFillColor(isCurrentPlayer ? sf::Color::Yellow : sf::Color::White);
            name.setPosition(INFO_START_X + INFO_PADDING, y + INFO_PADDING);
            target.draw(name);

            float x = INFO_START_X + INFO_PADDING;
            auto* mrx = dynamic_cast<state::MrX*>(player);

            for (int i = 0; i < 4; ++i)
            {
                // Mister X n'affiche que ses tickets noirs, les détectives tous les autres
                const bool isBlack = (i == state::Ticket::BlackTicket);
                if (isBlack != (mrx != nullptr)) {
                    continue;
                }
                const int count = player->getNbOfTickets(static_cast<state::Ticket>(i));
                if (count == -1) {
                    continue;
                }

                sf::Sprite& sprite = sprites[spriteIndex++];
                drawTicket(target, sprite, count, x, y + TICKET_OFFSET_Y);
                x += sprite.getTexture()->getSize().x + TICKET_SPACING_X;
            }

            if (mrx) {
                drawTicket(target, sprites[spriteIndex++], mrx->getNbDoubleTicket(), x, y + TICKET_OFFSET_Y);
            }
            y += PLAYER_SPACING;
        }
    }
    void InfoLayer::drawDoubleMove(sf::RenderTarget& target) const{
        auto* mrX = dynamic_cast<state::MrX*>(gameState.getCurrentPlayer());
        if (!mrX) {
            return;
        }

        constexpr float startX = INFO_START_X;
        const float startY = doubleMoveCardTop(gameState);
        const sf::FloatRect bounds = doubleMoveButtonBounds(gameState);

        const bool inProgress = !doubleMoveMessage.empty();
        const bool enabled = inProgress || mrX->hasDoubleTicket();

        sf::RectangleShape box(CARD_SIZE);
        box.setPosition(startX, startY);
        box.setFillColor(HIGHLIGHT_FILL_COLOR);
        box.setOutlineThickness(1.5f);
        box.setOutlineColor(HIGHLIGHT_COLOR);
        target.draw(box);

        sf::Text boxTitle("DOUBLE MOVE", font, 18);
        boxTitle.setStyle(sf::Text::Bold);
        boxTitle.setFillColor(sf::Color::White);
        boxTitle.setPosition(startX + INFO_PADDING, startY + INFO_PADDING);
        target.draw(boxTitle);

        sf::Text message(doubleMoveMessage, font, 15);
        setOriginToCenter(message, false);
        message.setPosition(startX + INFO_PADDING, startY + CARD_SIZE.y - BUTTON_HEIGHT * 1.5f);
        message.setFillColor(sf::Color::Yellow);
        target.draw(message);

        sf::RectangleShape buttonShape({bounds.width, bounds.height});
        buttonShape.setPosition(bounds.left, bounds.top);
        buttonShape.setFillColor(enabled ? HIGHLIGHT_COLOR : sf::Color(70, 80, 92));
        target.draw(buttonShape);

        sf::Text buttonText(inProgress ? "Cancel" : "Use double move", font, 18);
        setOriginToCenter(buttonText, false);
        buttonText.setFillColor(enabled ? sf::Color::Black : HIGHLIGHT_COLOR);
        buttonText.setPosition(bounds.left + INFO_PADDING, bounds.top + bounds.height / 2.f);
        target.draw(buttonText);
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

    }

    void InfoLayer::setDoubleMoveMessage(const std::string& message) { doubleMoveMessage = message; }

    bool InfoLayer::isDoubleMoveButtonClicked(sf::Vector2f position) const
    {
        auto* mrx = dynamic_cast<state::MrX*>(gameState.getCurrentPlayer());
        if (!mrx)
            return false;

        // Plus de double ticket : le bouton ne sert que s'il faut annuler un coup double en cours
        if (doubleMoveMessage.empty() && !mrx->hasDoubleTicket())
            return false;

        return doubleMoveButtonBounds(gameState).contains(position);
    }
}
