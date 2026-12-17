#include "Layer.h"
#include <SFML/Graphics.hpp>

namespace render {
    Layer::Layer (const state::GameState& gameState):gameState(gameState) {}
    Layer::~Layer () = default;

    void Layer::loadTextureFromFile(std::string fileName) {
        textures.push_back(std::make_unique<sf::Texture>());
        if (!textures.back()->loadFromFile(RESOURCE_DIR "/" + fileName))
            throw std::runtime_error("Failed to load " RESOURCE_DIR "/" + fileName);
    }

    void Layer::FitSpriteToCenter (sf::Sprite& sprite, sf::RenderTarget& target) {
        const sf::Vector2u textureSize = sprite.getTexture()->getSize();
        const sf::Vector2u windowSize = target.getSize();

        if (textureSize.x == 0 || textureSize.y == 0)
            throw std::runtime_error("Texture size error");

        const float scaleX = static_cast<float>(windowSize.x) / textureSize.x;
        const float scaleY = static_cast<float>(windowSize.y) / textureSize.y;

        float scale = std::max(scaleX, scaleY);

        sprite.setScale(scale,scale);
        sprite.setPosition(0,0);
    }
}