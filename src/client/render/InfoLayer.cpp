#include "InfoLayer.h"
#include <string>

#include <iostream>
#include <SFML/Graphics.hpp>

#include "state/MrX.h"

namespace render {

    InfoLayer::InfoLayer(const state::GameState& gameState):gameState(gameState){}

    static sf::Font font;

    void InfoLayer::init()
    {
        // Load moves textures
        textures.push_back(std::make_unique<sf::Texture>());
        if (!textures.back()->loadFromFile(RESOURCE_DIR "/move_none.png"))
            throw std::runtime_error("Failed to load emptyMove.png");

        textures.push_back(std::make_unique<sf::Texture>());
        if (!textures.back()->loadFromFile(RESOURCE_DIR "/move_taxi.png"))
            throw std::runtime_error("Failed to load busMove.png");

        textures.push_back(std::make_unique<sf::Texture>());
        if (!textures.back()->loadFromFile(RESOURCE_DIR "/move_bus.png"))
            throw std::runtime_error("Failed to load busMove.png");

        textures.push_back(std::make_unique<sf::Texture>());
        if (!textures.back()->loadFromFile(RESOURCE_DIR "/move_train.png"))
            throw std::runtime_error("Failed to load busMove.png");

        textures.push_back(std::make_unique<sf::Texture>());
        if (!textures.back()->loadFromFile(RESOURCE_DIR "/move_black.png"))
            throw std::runtime_error("Failed to load busMove.png");

        // Load ticket textures
        textures.push_back(std::make_unique<sf::Texture>());
        if (!textures.back()->loadFromFile(RESOURCE_DIR "/ticket_taxi.png"))
            throw std::runtime_error("Failed to load busMove.png");

        textures.push_back(std::make_unique<sf::Texture>());
        if (!textures.back()->loadFromFile(RESOURCE_DIR "/ticket_bus.png"))
            throw std::runtime_error("Failed to load busMove.png");

        textures.push_back(std::make_unique<sf::Texture>());
        if (!textures.back()->loadFromFile(RESOURCE_DIR "/ticket_train.png"))
            throw std::runtime_error("Failed to load busMove.png");

        textures.push_back(std::make_unique<sf::Texture>());
        if (!textures.back()->loadFromFile(RESOURCE_DIR "/ticket_black.png"))
            throw std::runtime_error("Failed to load busMove.png");

        // Create 24 emptyMove sprites
        for (int i = 0; i < 24; ++i)
        {
            sprites.emplace_back(*textures[0]);
        }

        if (!font.loadFromFile(RESOURCE_DIR "/arial.ttf"))
            throw std::runtime_error("Failed to load font");
        // Ticket counters : les 4 images ticket_... et leurs textes (mis à jour dans draw)
        for (int i = 0; i < 4; ++i)
        {
            sprites.emplace_back(*textures[5 + i]);
            texts.emplace_back("0", font, 22);
            texts.back().setFillColor(sf::Color::White);
        }
    }

    void InfoLayer::draw(sf::RenderTarget& target)
    {
        const sf::Vector2u windowSize = target.getSize();

        const float panelHeight = 70.f;
        const float panelWidth = static_cast<float>(windowSize.x);

        sf::RectangleShape panel({panelWidth, panelHeight});

        panel.setFillColor(sf::Color(0, 0, 0));
        panel.setOutlineColor(sf::Color::Black);
        panel.setOutlineThickness(2.f);

        panel.setPosition(
            (windowSize.x - panelWidth) / 2.f,
            windowSize.y - panelHeight
        );
        target.draw(panel);

        // Position the 24 ticket sprites
        const float spriteSize = 45.f;
        const float spriteSpacing = 15.f;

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
        for (int i = 0; i < 24; ++i)
        {
            std::size_t textureIndex = 0;

            if (static_cast<std::size_t>(i) < history.size())
            {
                switch (history[i].second)
                {
                case state::Ticket::TaxiTicket:
                    textureIndex = 1;
                    break;

                case state::Ticket::BusTicket:
                    textureIndex = 2;
                    break;

                case state::Ticket::TrainTicket:
                    textureIndex = 3;
                    break;

                case state::Ticket::BlackTicket:
                    textureIndex = 4;
                    break;
                }
            }
            // Update the texture only if it has changed
            if (sprites[i].getTexture() != textures[textureIndex].get())
            {
                sprites[i].setTexture(*textures[textureIndex], true);
            }
            const sf::Vector2u textureSize = sprites[i].getTexture()->getSize();

            const float scale = spriteSize / std::max(textureSize.x, textureSize.y);

            sprites[i].setScale(scale, scale);

            sprites[i].setPosition( windowSize.x + (i - 24) * (spriteSize + spriteSpacing),
                windowSize.y - panelHeight +
                    (panelHeight - textureSize.y * scale) / 2.f
            );

            target.draw(sprites[i]);
        }

        const float startX = 30.f;
        const float startY = 30.f;
        const float spacing = 55.f;


        // Compteurs : tickets du joueur dont c'est le tour
        state::Player* current = gameState.getCurrentPlayer();
        bool currentIsMrX = (dynamic_cast<state::MrX*>(current) != nullptr);
        for (std::size_t i = 0; i < texts.size(); ++i)
        {
            state::Ticket ticket = static_cast<state::Ticket>(i);    // 0 taxi, 1 bus, 2 métro, 3 Black
            if (current == nullptr)
                texts[i].setString("0");
            else if (currentIsMrX && ticket != state::BlackTicket)
                texts[i].setString(L"\u221E");                        // ∞ : illimité pour Mr X
            else
                texts[i].setString(std::to_string(current->getNbOfTickets(ticket)));
        }

        for (std::size_t i = 0; i < texts.size(); ++i)
        {
            const sf::Vector2u textureSize = textures[5 + i]->getSize();

            const float scale = spriteSize / std::max(textureSize.x, textureSize.y);

            sprites[24 + i].setScale(scale, scale);

            sprites[24 + i].setPosition(
                startX,
                startY + i * spacing
            );
            texts[i].setPosition(
                startX + 55.f,
                startY + 10 + i * spacing
            );
            target.draw(sprites[24 + i]);
            target.draw(texts[i]);
        }
    }
    void InfoLayer::update()
    {
        std::cout << "InfoLayer notified" << std::endl;
    }

    /*void InfoLayer::hideSelection()
    {
        showSelection = false;
    }*/
}
