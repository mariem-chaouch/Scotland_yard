#include <boost/test/unit_test.hpp>

#include "../../src/client/TransportSelection.h"

BOOST_AUTO_TEST_CASE(MrXTransportWheelMatchesDisplayedSectors)
{
    BOOST_CHECK(render::ticketForWheelSector(0, true) == state::TaxiTicket);
    BOOST_CHECK(render::ticketForWheelSector(1, true) == state::BlackTicket);
    BOOST_CHECK(render::ticketForWheelSector(2, true) == state::TrainTicket);
    BOOST_CHECK(render::ticketForWheelSector(3, true) == state::BusTicket);
    BOOST_CHECK(!render::ticketForWheelSector(4, true));
}

BOOST_AUTO_TEST_CASE(DetectiveTransportWheelDoesNotOfferBlackTicket)
{
    BOOST_CHECK(render::ticketForWheelSector(0, false) == state::TaxiTicket);
    BOOST_CHECK(render::ticketForWheelSector(1, false) == state::TrainTicket);
    BOOST_CHECK(render::ticketForWheelSector(2, false) == state::BusTicket);
    BOOST_CHECK(!render::ticketForWheelSector(3, false));
}
