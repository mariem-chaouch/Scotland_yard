#include "GameOverlayLayer.h"

#include <SFML/Graphics.hpp>
#include <stdexcept>

#include "engine.h"

namespace render {

    namespace {
        const auto OVERLAY_COLOR = sf::Color(5, 16, 29, 235);
        const auto BUTTON_COLOR = sf::Color(180, 30, 30);
        const auto TEXT_COLOR = sf::Color::White;

        constexpr float BUTTON_WIDTH = 360.f;
        constexpr float BUTTON_HEIGHT = 80.f;

        sf::Font font;

        sf::Sprite newspaper;

        sf::RectangleShape overlay;
        sf::RectangleShape button;

        sf::Text titleText;
        sf::Text messageText;
        sf::Text buttonText;

        OverlayType type = OverlayType::NONE;

        void centerText(sf::Text& text, float x, float y)
        {
            const auto bounds = text.getLocalBounds();

            text.setOrigin(
                bounds.left + bounds.width / 2.f,
                bounds.top + bounds.height / 2.f
            );

            text.setPosition(x, y);
        }

        // Texte du gagnant quand la partie est finie
        std::string winnerText(const state::GameState& gameState)
        {
            int capturer = engine::Rules::getCapturer(gameState);
            if (capturer >= 0)
                return gameState.getPlayers()[capturer]->getDisplayName()
                       + " caught Mister X! Detectives win.";
            return "Mister X wins!";
        }

    }

    GameOverlayLayer::GameOverlayLayer (const state::GameState& gameState):gameState(gameState){}

    void GameOverlayLayer::init()
    {
        const std::string fontPath = RESOURCE_DIR "/arial.ttf";

        if (!font.loadFromFile(fontPath))
            throw std::runtime_error("Failed to load font: " + fontPath);

        loadTextureFromFile("GameOver_bg.png");
        newspaper.setTexture(*textures.back());

        overlay.setFillColor(OVERLAY_COLOR);

        button.setFillColor(BUTTON_COLOR);
        button.setOutlineThickness(3.f);
        button.setOutlineColor(sf::Color::White);
    }

    void GameOverlayLayer::showTurnTransition(const std::string& playerName)
    {
        type = TURN_TRANSITION;

        titleText.setFont(font);
        titleText.setString("End of turn");
        titleText.setCharacterSize(48);
        titleText.setFillColor(TEXT_COLOR);

        messageText.setFont(font);
        messageText.setString(playerName + "'s turn");
        messageText.setCharacterSize(32);
        messageText.setFillColor(TEXT_COLOR);

        buttonText.setFont(font);
        buttonText.setString("Next player");
        buttonText.setCharacterSize(30);
        buttonText.setFillColor(TEXT_COLOR);
    }

    void GameOverlayLayer::showGameOver(
    )
    {
        std::string winner = winnerText(gameState);
        type = GAME_OVER;

        titleText.setFont(font);
        titleText.setString("Game over");
        titleText.setCharacterSize(56);
        titleText.setFillColor(TEXT_COLOR);

        messageText.setFont(font);
        messageText.setString(winner);
        messageText.setCharacterSize(32);
        messageText.setFillColor(TEXT_COLOR);

        buttonText.setFont(font);
        buttonText.setString("Main menu");
        buttonText.setCharacterSize(30);
        buttonText.setFillColor(TEXT_COLOR);
    }

    void GameOverlayLayer::hide()
    {
        type = NONE;
    }

    void GameOverlayLayer::draw(sf::RenderTarget& target)
    {
        if (type == NONE)
            return;

        const auto size = target.getSize();

        const float centerX = size.x / 2.f;
        const float centerY = size.y / 2.f;

        // Background
        if (type == GAME_OVER)
        {
            FitSpriteToCenter(newspaper, target);
            target.draw(newspaper);
        }
        else
        {
            overlay.setSize({
                static_cast<float>(size.x),
                static_cast<float>(size.y)
            });

            target.draw(overlay);
        }

        // Title
        centerText(titleText, centerX, centerY - 90.f);
        target.draw(titleText);

        // Message
        centerText(messageText, centerX, centerY - 20.f);
        target.draw(messageText);

        // Button
        button.setSize({BUTTON_WIDTH, BUTTON_HEIGHT});

        button.setPosition(
            centerX - BUTTON_WIDTH / 2.f,
            centerY + 40.f
        );

        target.draw(button);

        // Button text
        centerText(
            buttonText,
            centerX,
            centerY + 40.f + BUTTON_HEIGHT / 2.f
        );

        target.draw(buttonText);

        // Keyboard hint
        sf::Text hint("(or press Enter)", font, 18);
        hint.setFillColor(TEXT_COLOR);

        centerText(
            hint,
            centerX,
            centerY + 40.f + BUTTON_HEIGHT + 30.f
        );

        target.draw(hint);
    }

    bool GameOverlayLayer::isButtonClicked(
        sf::Vector2f position
    ) const
    {
        return type != NONE &&
               button.getGlobalBounds().contains(position);
    }

}
