#include "Layer.h"
#include <SFML/Graphics.hpp>

namespace render {
    Layer::Layer () = default;
    Layer::~Layer () = default;

    void Layer::loadTextureFromFile(std::string fileName) {
        textures.push_back(std::make_unique<sf::Texture>());
        if (!textures.back()->loadFromFile(RESOURCE_DIR "/" + fileName))
            throw std::runtime_error("Failed to load " RESOURCE_DIR "/" + fileName);
    }
}