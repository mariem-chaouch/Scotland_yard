#include "MainMenuLayer.h"

#include <iostream>
#include <SFML/Graphics.hpp>

namespace render {

    const sf::Vector2f START_BUTTON_POS = {1200,700};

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
        FitSpriteToCenter(sprites[0], target);

        target.draw(sprites[0]);

        sprites[1].setPosition(START_BUTTON_POS.x, START_BUTTON_POS.y);

        target.draw(sprites[1]);

    }

    bool MainMenuLayer::isStartButtonClicked(sf::Vector2f position)
    {
        return sprites[1].getGlobalBounds().contains(position);
    }
}