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

        void centerText(sf::Text& text, float x, float y)
        {
            const auto bounds = text.getLocalBounds();
            text.setOrigin(bounds.left + bounds.width / 2.f,bounds.top + bounds.height / 2.f);
            text.setPosition(x, y);
        }

        // Texte du gagnant quand la partie est finie
        std::string winnerText(const state::GameState& gameState)
        {
            if (engine::Rules::getWinner(gameState) != engine::DETECTIVES)
                return "Mister X wins!";

            const int capturer = engine::Rules::getCapturer(gameState);
            if (capturer >= 0)
                return gameState.getPlayers()[capturer]->getDisplayName()
                       + " caught Mister X! Detectives win.";
            return "Mister X is trapped! Detectives win.";
        }

    }

    GameOverlayLayer::GameOverlayLayer (const state::GameState& gameState):gameState(gameState){}

    void GameOverlayLayer::init()
    {
        type = NONE;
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
        setContent("End of turn", 48, playerName + "'s turn", "Next player");
    }

    void GameOverlayLayer::showGameOver()
    {
        type = GAME_OVER;
        setContent("Game over", 56, winnerText(gameState), "Main menu");
    }

    void GameOverlayLayer::hide()
    {
        type = NONE;
    }

    void GameOverlayLayer::draw(sf::RenderTarget& target)
    {
        if (type == NONE) {
            return;
        }

        const auto size = target.getSize();

        const float centerX = size.x / 2.f;
        const float centerY = size.y * (type == GAME_OVER ? 0.65f : 0.5f);
        
        // Background
        if (type == GAME_OVER){
            FitSpriteToCenter(newspaper, target);
            target.draw(newspaper);
        }
        else{
            overlay.setSize({static_cast<float>(size.x),static_cast<float>(size.y)});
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
        button.setPosition(centerX - BUTTON_WIDTH / 2.f,centerY + 40.f);
        target.draw(button);

        // Button text
        centerText(buttonText,centerX,centerY + 40.f + BUTTON_HEIGHT / 2.f);
        target.draw(buttonText);
    }

    bool GameOverlayLayer::isButtonClicked(sf::Vector2f position) const{
        return type != NONE && button.getGlobalBounds().contains(position);
    }

    void GameOverlayLayer::setupText(sf::Text& text, const std::string& content, unsigned int size) const {
        text.setFont(font);
        text.setString(content);
        text.setCharacterSize(size);
        text.setFillColor(TEXT_COLOR);
    }

    void GameOverlayLayer::setContent(const std::string& title, unsigned int titleSize,
                    const std::string& message, const std::string& buttonLabel){
        setupText(titleText, title, titleSize);
        setupText(messageText, message, 32);
        setupText(buttonText, buttonLabel, 30);
    }
}
