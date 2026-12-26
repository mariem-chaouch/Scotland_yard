
#include <cmath>
#include <optional>
#include <boost/test/unit_test.hpp>
#include <SFML/System/Vector2.hpp>

#include "render/TicketSelector.h"

using namespace render;
using namespace state;

namespace {
    const sf::Vector2f CENTER(300.f, 300.f);
    constexpr float PI = 3.14159265358979f;

    boost::test_tools::assertion_result hasDisplay(boost::unit_test::test_unit_id){
        return std::getenv("DISPLAY") != nullptr;
    }

    // Angle depuis le haut, sens horaire, calculé indépendamment du code testé
    float angleOf(float dx, float dy)
    {
        float a = std::atan2(dy, dx) * 180.f / PI + 90.f;
        if (a < 0.f) a += 360.f;
        return a;
    }

    Ticket expectedTicket(float dx, float dy, bool isMrX){
        const float a = angleOf(dx, dy);
        if (isMrX) {
            constexpr Ticket order[] = {TaxiTicket, BlackTicket, TrainTicket, BusTicket};
            return order[static_cast<int>(a / 90.f)];
        }
        constexpr Ticket order[] = {TaxiTicket, TrainTicket, BusTicket};
        return order[static_cast<int>(a / 120.f)];
    }

    std::map<Ticket, int> scan(const TicketSelector& selector, bool isMrX){
        std::map<Ticket, int> found;
        for (int ix = -69; ix <= 69; ix += 2) {
            for (int iy = -69; iy <= 69; iy += 2) {
                const auto ticket = selector.ticketAt({CENTER.x + ix, CENTER.y + iy});
                if (!ticket) continue;
                found[*ticket]++;
                BOOST_CHECK(*ticket == expectedTicket(static_cast<float>(ix),
                                                      static_cast<float>(iy), isMrX));
            }
        }
        return found;
    }
}

BOOST_AUTO_TEST_CASE(TestSelectorHiddenByDefault, * boost::unit_test::precondition(hasDisplay)){
    TicketSelector selector;
    selector.init();

    BOOST_CHECK(!selector.isVisible());
    BOOST_CHECK(!selector.ticketAt(CENTER));
}

BOOST_AUTO_TEST_CASE(TestSelectorShowAndHide, * boost::unit_test::precondition(hasDisplay)){
    TicketSelector selector;
    selector.init();

    selector.show(CENTER, 42, true);
    BOOST_CHECK(selector.isVisible());
    BOOST_CHECK_EQUAL(selector.getStationId(), 42);

    selector.hide();
    BOOST_CHECK(!selector.isVisible());
    BOOST_CHECK_EQUAL(selector.getStationId(), -1);
    BOOST_CHECK(!selector.ticketAt({CENTER.x + 31.f, CENTER.y - 31.f}));
}

BOOST_AUTO_TEST_CASE(TestMrXSelectorOffersFourTickets, * boost::unit_test::precondition(hasDisplay)){
    TicketSelector selector;
    selector.init();
    selector.show(CENTER, 1, true);

    const auto found = scan(selector, true);

    BOOST_CHECK_EQUAL(found.size(), 4u);
    BOOST_CHECK(found.count(TaxiTicket));
    BOOST_CHECK(found.count(BlackTicket));
    BOOST_CHECK(found.count(TrainTicket));
    BOOST_CHECK(found.count(BusTicket));
}

BOOST_AUTO_TEST_CASE(TestDetectiveSelectorHasNoBlackTicket, * boost::unit_test::precondition(hasDisplay)){
    TicketSelector selector;
    selector.init();
    selector.show(CENTER, 1, false);

    const auto found = scan(selector, false);

    BOOST_CHECK_EQUAL(found.size(), 3u);
    BOOST_CHECK(found.count(TaxiTicket));
    BOOST_CHECK(found.count(TrainTicket));
    BOOST_CHECK(found.count(BusTicket));
    BOOST_CHECK(!found.count(BlackTicket));
}

BOOST_AUTO_TEST_CASE(TestSelectorIgnoresHoleAndOutside, * boost::unit_test::precondition(hasDisplay)){
    TicketSelector selector;
    selector.init();
    selector.show(CENTER, 1, true);

    BOOST_CHECK(!selector.ticketAt(CENTER));                                   // trou central
    BOOST_CHECK(!selector.ticketAt({CENTER.x + 500.f, CENTER.y}));             // loin de la roue
    BOOST_CHECK(!selector.ticketAt({CENTER.x - 500.f, CENTER.y - 500.f}));
}

BOOST_AUTO_TEST_CASE(TestSelectorGreysForbiddenTickets, * boost::unit_test::precondition(hasDisplay)){
    TicketSelector selector;
    selector.init();
    selector.show(CENTER, 1, true);

    // Un point visible du secteur taxi
    sf::Vector2f taxiPoint;
    bool found = false;
    for (int ix = 1; ix <= 69 && !found; ix += 2) {
        for (int iy = -1; iy >= -69 && !found; iy -= 2) {
            const sf::Vector2f p(CENTER.x + ix, CENTER.y + iy);
            if (selector.ticketAt(p) == std::optional<Ticket>(TaxiTicket)) {
                taxiPoint = p;
                found = true;
            }
        }
    }
    BOOST_REQUIRE(found);

    sf::RenderTexture canvas;
    BOOST_REQUIRE(canvas.create(600, 600));

    auto pixelAt = [&]() {
        canvas.clear(sf::Color::Black);
        selector.draw(canvas);
        canvas.display();
        return canvas.getTexture().copyToImage().getPixel(
            static_cast<unsigned>(taxiPoint.x), static_cast<unsigned>(taxiPoint.y));
    };

    selector.setAllowedTickets({TaxiTicket, BusTicket, TrainTicket, BlackTicket});
    const sf::Color allowedPixel = pixelAt();

    selector.setAllowedTickets({BusTicket, TrainTicket, BlackTicket});   // taxi interdit
    const sf::Color forbiddenPixel = pixelAt();

    BOOST_CHECK(allowedPixel != forbiddenPixel);
}

BOOST_AUTO_TEST_CASE(TestSelectorDrawHiddenDoesNothing, * boost::unit_test::precondition(hasDisplay)){
    TicketSelector selector;
    selector.init();

    sf::RenderTexture canvas;
    BOOST_REQUIRE(canvas.create(600, 600));
    canvas.clear(sf::Color::Black);
    BOOST_CHECK_NO_THROW(selector.draw(canvas));
}