#include "GameOverLayer.h"

#include <iostream>
#include <SFML/Graphics.hpp>

namespace render {

    GameOverLayer::GameOverLayer()
    {
    }

    static sf::Font font;

    void GameOverLayer::init()
    {
        textures.push_back(std::make_unique<sf::Texture>());

        std::string path = RESOURCE_DIR "/GameOver_bg.png";
        if (!textures.back()->loadFromFile(path))
            throw std::runtime_error("Failed to load " + path);


        sprites.emplace_back(*textures[0]);

        path = RESOURCE_DIR "/arial.ttf";
        if (!font.loadFromFile(path))
            throw std::runtime_error("Failed to load font " + path);
    }

    void GameOverLayer::draw(sf::RenderTarget& target)
    {
        const sf::Vector2u textureSize = textures[0]->getSize();
        const sf::Vector2u windowSize = target.getSize();

        if (textureSize.x == 0 || textureSize.y == 0)
            return;

        const float scaleX =
            static_cast<float>(windowSize.x) / textureSize.x;

        const float scaleY =
            static_cast<float>(windowSize.y) / textureSize.y;

        float scale = std::max(scaleX, scaleY);


        sprites[0].setScale(scale,scale);

        sprites[0].setPosition(0,0);

        target.draw(sprites[0]);
    }
}