#include "MainMenuLayer.h"

#include <iostream>
#include <SFML/Graphics.hpp>

namespace render {

    const sf::Vector2f START_BUTTON_POS = {1200,700};
    constexpr int BACKGROUND_INDEX = 0;
    constexpr int START_BUTTON_INDEX = 1;

    MainMenuLayer::MainMenuLayer(){}

    static sf::Font font;

    void MainMenuLayer::init()
    {
        loadTextureFromFile("MainMenu_bg.png");
        sprites.emplace_back(*textures.back());

        loadTextureFromFile("startButton.png");
        sprites.emplace_back(*textures.back());
    }

    void MainMenuLayer::draw(sf::RenderTarget& target)
    {
        FitSpriteToCenter(sprites[BACKGROUND_INDEX], target);

        target.draw(sprites[BACKGROUND_INDEX]);

        sprites[START_BUTTON_INDEX].setPosition(START_BUTTON_POS.x, START_BUTTON_POS.y);

        target.draw(sprites[START_BUTTON_INDEX]);

    }

    bool MainMenuLayer::isStartButtonClicked(sf::Vector2f position)
    {
        return sprites[START_BUTTON_INDEX].getGlobalBounds().contains(position);
    }
}