#include "TicketSelector.h"

#include <optional>
#include <cmath>

namespace {
    constexpr float FULL_TURN = 360.f;
    constexpr float PI = 3.14159265358979f;
    constexpr sf::Uint8 ALPHA_THRESHOLD = 10;

    const sf::Color ALLOWED_COLOR = sf::Color::White;
    const sf::Color FORBIDDEN_COLOR(90, 90, 90, 150);


    // Angle depuis le haut, sens horaire, dans [0, 360[
    float angleFromTop(sf::Vector2f offset) {
        float angle = std::atan2(offset.y, offset.x) * 180.f / PI + 90.f;
        if (angle < 0.f)        angle += FULL_TURN;
        if (angle >= FULL_TURN) angle -= FULL_TURN;
        return angle;
    }

    // ticketForAngle ne connaît plus Mister X : il reçoit la liste des secteurs
    state::Ticket ticketForAngle(float angle, const std::vector<state::Ticket>& sectors) {
        const float sectorSize = FULL_TURN / sectors.size();       // 90 ou 120
        return sectors[static_cast<size_t>(angle / sectorSize)];
    }

    // Le pixel du sprite sous ce point est-il visible ?
    bool isOpaqueAt(const sf::Sprite& sprite, sf::Vector2f topLeft, sf::Vector2f click) {
        const sf::Texture* texture = sprite.getTexture();
        const sf::Vector2u size = texture->getSize();
        const float x = click.x - topLeft.x;
        const float y = click.y - topLeft.y;
        if (x < 0.f || y < 0.f || x >= size.x || y >= size.y) {
            return false;
        }
        return texture->copyToImage().getPixel(
            static_cast<unsigned>(x), static_cast<unsigned>(y)).a > ALPHA_THRESHOLD;
    }

    const std::vector<state::Ticket>& sectorsFor(bool isMrX) {
        static const std::vector<state::Ticket> mrx = {state::TaxiTicket, state::BlackTicket, state::TrainTicket, state::BusTicket};
        static const std::vector<state::Ticket> detective = {state::TaxiTicket, state::TrainTicket, state::BusTicket};
        return isMrX ? mrx : detective;
    }
}

namespace render {
    void TicketSelector::init(){
        allowedTickets = {state::TaxiTicket, state::BusTicket, state::TrainTicket, state::BlackTicket};

        textures.clear();
        mrxSprites.clear();
        detectiveSprites.clear();

        // Ajoute un sprite rangé sous son ticket dans la table donnée
        auto add = [this](std::map<state::Ticket, sf::Sprite>& sprites,state::Ticket ticket, const std::string& file){
            auto texture = std::make_unique<sf::Texture>();
            if (!texture->loadFromFile(std::string(RESOURCE_DIR) + "/" + file))
                throw std::runtime_error("TicketSelector : texture introuvable : " + file);
            textures.push_back(std::move(texture));
            sprites.emplace(ticket, sf::Sprite(*textures.back()));
        };

        add(mrxSprites, state::TrainTicket, "selection4_train.png");
        add(mrxSprites, state::TaxiTicket,  "selection4_taxi.png");
        add(mrxSprites, state::BusTicket,   "selection4_bus.png");
        add(mrxSprites, state::BlackTicket, "selection4_black.png");

        add(detectiveSprites, state::TrainTicket, "selection3_train.png");
        add(detectiveSprites, state::TaxiTicket,  "selection3_taxi.png");
        add(detectiveSprites, state::BusTicket,   "selection3_bus.png");

        visible = false;
    }

    void TicketSelector::show(sf::Vector2f position, int station, bool isMrx){
        center = position;
        stationId = station;
        isMrX = isMrx;
        visible = true;
    }

    void TicketSelector::hide(){
        visible = false;
        stationId = -1;
    }

    bool TicketSelector::isVisible() const{
        return visible;
    }

    int TicketSelector::getStationId() const{
        return stationId;
    }

    void TicketSelector::draw(sf::RenderTarget& target){
        if (!visible) {
            return;
        }

        auto& sprites = isMrX ? mrxSprites : detectiveSprites;
        for (auto& [ticket, sprite] : sprites){
            const sf::Vector2u size = sprite.getTexture()->getSize();
            sprite.setPosition(center.x - size.x / 2.f, center.y - size.y / 2.f);

            const bool allowed = allowedTickets.count(ticket) > 0;
            sprite.setColor(allowed ? ALLOWED_COLOR : FORBIDDEN_COLOR);
            target.draw(sprite);
        }
    }

    std::optional<state::Ticket> TicketSelector::ticketAt(sf::Vector2f click) const {
        if (!visible) {
            return std::nullopt;
        }

        const sf::Vector2f offset = click - center;
        const state::Ticket ticket = ticketForAngle(angleFromTop(offset), sectorsFor(isMrX));

        const auto& sprites = isMrX ? mrxSprites : detectiveSprites;
        const auto it = sprites.find(ticket);
        if (it == sprites.end()) {
            return std::nullopt;
        }

        const sf::Vector2u size = it->second.getTexture()->getSize();
        const sf::Vector2f topLeft(center.x - size.x / 2.f, center.y - size.y / 2.f);
        if (!isOpaqueAt(it->second, topLeft, click)) {
            return std::nullopt;
        }
        return ticket;
    }

    void TicketSelector::setAllowedTickets(const std::set<state::Ticket>& tickets){
        allowedTickets = tickets;
    }

}