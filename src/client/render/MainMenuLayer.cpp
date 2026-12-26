#include "MainMenuLayer.h"

#include <iostream>
#include <string>
#include <SFML/Graphics.hpp>

#include "ai/AILevel.h"

namespace render {

    const sf::Vector2f START_BUTTON_POS = {1200,700};
    const sf::Vector2f PANEL_POS = {1203.f, 350.f};     // coin haut-gauche du panneau
    constexpr float PANEL_WIDTH = 402.f;                // même largeur que START GAME
    constexpr float PANEL_PADDING = 20.f;
    constexpr float ROW_HEIGHT = 56.f;
    constexpr float LABEL_WIDTH = 150.f;
    const sf::Vector2f LEVEL_BUTTON_SIZE = {210.f, 44.f};
    const sf::Color GOLD(212, 175, 55);
    constexpr int BACKGROUND_INDEX = 0;
    constexpr int START_BUTTON_INDEX = 1;
    constexpr int NB_MRX_LEVELS = 4;         // HUMAN, RANDOM, HEURISTIC, ADVANCED
    constexpr int NB_DETECTIVE_LEVELS = 2;   // HUMAN, RANDOM


    static sf::Font font;

    namespace {
        sf::FloatRect levelButtonRect(int player){
            return sf::FloatRect(
                PANEL_POS.x + PANEL_PADDING + LABEL_WIDTH,
                PANEL_POS.y + PANEL_PADDING + player * ROW_HEIGHT + (ROW_HEIGHT - LEVEL_BUTTON_SIZE.y) / 2.f,
                LEVEL_BUTTON_SIZE.x, LEVEL_BUTTON_SIZE.y);
        }

        std::string playerLabel(int i){
            return (i == 0) ? "Mister X" : "Detective " + std::to_string(i);
        }

        std::string levelName(ai::AILevel level){
            switch (level){
                case ai::HUMAN:     return "Human";
                case ai::RANDOM:    return "AI - Random";
                case ai::HEURISTIC: return "AI - Heuristic";
                case ai::ADVANCED:  return "AI - Advanced";
                default:            return "?";
            }
        }

        const sf::FloatRect LOAD_BUTTON_RECT(1203.f, 850.f, 402.f, 70.f);

        void drawLoadButton(sf::RenderTarget& target) {
            sf::RectangleShape button({LOAD_BUTTON_RECT.width, LOAD_BUTTON_RECT.height});
            button.setPosition(LOAD_BUTTON_RECT.left, LOAD_BUTTON_RECT.top);
            button.setFillColor(sf::Color(5, 16, 29, 220));
            button.setOutlineThickness(2.f);
            button.setOutlineColor(sf::Color(212, 175, 55));
            target.draw(button);

            sf::Text text("LOAD GAME", font, 30);
            text.setStyle(sf::Text::Bold);
            text.setFillColor(sf::Color(212, 175, 55));
            const sf::FloatRect bounds = text.getLocalBounds();
            text.setOrigin(bounds.left + bounds.width / 2.f, bounds.top + bounds.height / 2.f);
            text.setPosition(LOAD_BUTTON_RECT.left + LOAD_BUTTON_RECT.width / 2.f,
                             LOAD_BUTTON_RECT.top + LOAD_BUTTON_RECT.height / 2.f);
            target.draw(text);
        }
    }

    MainMenuLayer::MainMenuLayer(int nbPlayers,const state::GameState& gameState):Layer(gameState),levels(nbPlayers, ai::HUMAN) {

    }

    void MainMenuLayer::init()
    {
        loadTextureFromFile("MainMenu_bg.png");
        sprites.emplace_back(*textures.back());

        loadTextureFromFile("startButton.png");
        sprites.emplace_back(*textures.back());

        if (!font.loadFromFile(RESOURCE_DIR "/arial.ttf"))
            std::cerr << "MainMenuLayer : police introuvable" << std::endl;
    }

    void MainMenuLayer::draw(sf::RenderTarget& target)
    {
        FitSpriteToCenter(sprites[BACKGROUND_INDEX], target);
        target.draw(sprites[BACKGROUND_INDEX]);

        sprites[START_BUTTON_INDEX].setPosition(START_BUTTON_POS.x, START_BUTTON_POS.y);
        target.draw(sprites[START_BUTTON_INDEX]);

        // Panneau semi-transparent derrière les lignes
        sf::RectangleShape panel(sf::Vector2f(PANEL_WIDTH,
                                 levels.size() * ROW_HEIGHT + 2.f * PANEL_PADDING));
        panel.setPosition(PANEL_POS);
        panel.setFillColor(sf::Color(5, 16, 29, 200));
        panel.setOutlineThickness(2.f);
        panel.setOutlineColor(GOLD);
        target.draw(panel);

        for (int i = 0; i < (int) levels.size(); i++)
        {
            const sf::FloatRect r = levelButtonRect(i);
            const float centerY = r.top + r.height / 2.f;

            // Nom du joueur, aligné à gauche et centré verticalement
            sf::Text label(playerLabel(i), font, 26);
            label.setStyle(sf::Text::Bold);
            label.setFillColor(GOLD);
            const sf::FloatRect lb = label.getLocalBounds();
            label.setOrigin(lb.left, lb.top + lb.height / 2.f);
            label.setPosition(PANEL_POS.x + PANEL_PADDING, centerY);
            target.draw(label);

            // Bouton de niveau
            sf::RectangleShape button(sf::Vector2f(r.width, r.height));
            button.setPosition(r.left, r.top);
            button.setFillColor(levels[i] == ai::HUMAN ? sf::Color(20, 45, 90)
                                                       : sf::Color(110, 45, 30));
            button.setOutlineThickness(2.f);
            button.setOutlineColor(GOLD);
            target.draw(button);

            sf::Text text(levelName(levels[i]), font, 24);
            text.setFillColor(sf::Color::White);
            const sf::FloatRect tb = text.getLocalBounds();
            text.setOrigin(tb.left + tb.width / 2.f, tb.top + tb.height / 2.f);
            text.setPosition(r.left + r.width / 2.f, centerY);
            target.draw(text);
        }
        drawLoadButton(target);
    }

    bool MainMenuLayer::isStartButtonClicked(sf::Vector2f position)
    {
        return sprites[START_BUTTON_INDEX].getGlobalBounds().contains(position);
    }

    // Mr X peut choisir chaque IA disponible; les détectives restent humains ou aléatoires.
    bool MainMenuLayer::onLevelButtonClicked(sf::Vector2f position)
    {
        for (int i = 0; i < static_cast<int>(levels.size()); i++)
        {
            if (levelButtonRect(i).contains(position))
            {
                const int levelCount = i == 0 ? NB_MRX_LEVELS : NB_DETECTIVE_LEVELS;
                levels[i] = static_cast<ai::AILevel>(
                    (static_cast<int>(levels[i]) + 1) % levelCount);
                return true;
            }
        }
        return false;
    }

    const std::vector<ai::AILevel>& MainMenuLayer::getLevels() const{
        return levels;
    }

    bool MainMenuLayer::isLoadButtonClicked(sf::Vector2f position) const {
        return LOAD_BUTTON_RECT.contains(position);
    }
}
