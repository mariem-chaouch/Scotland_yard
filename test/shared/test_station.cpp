#ifndef BOOST_TEST_MODULE
#define BOOST_TEST_MODULE SharedTest
#endif
#ifndef BOOST_TEST_DYN_LINK
#define BOOST_TEST_DYN_LINK
#endif

#include <boost/test/unit_test.hpp>

#include "../../src/shared/state/Station.h"

#include "state.h"

using namespace ::state;

BOOST_AUTO_TEST_CASE(TestStationDefaultConstructor){
    const Station s;
    BOOST_CHECK_EQUAL(s.getId(), 0);
    BOOST_CHECK_EQUAL(s.getPosition().x, 0.0f);
    BOOST_CHECK_EQUAL(s.getPosition().y, 0.0f);
    BOOST_CHECK(!s.isTaken());
}

BOOST_AUTO_TEST_CASE(TestStationConstructor)
{
    const Station s(5, Point{.x = 10, .y = 20});

    BOOST_CHECK_EQUAL(s.getId(), 5);
    BOOST_CHECK_EQUAL(s.getPosition().x, 10.0f);
    BOOST_CHECK_EQUAL(s.getPosition().y, 20.0f);
    BOOST_CHECK(!s.isTaken());
}

BOOST_AUTO_TEST_CASE(TestStationSetTaken)
{
    Station s(1, Point{.x = 1, .y = 2});

    s.setTaken(true);
    BOOST_CHECK(s.isTaken());

    s.setTaken(false);
    BOOST_CHECK(!s.isTaken());
}

BOOST_AUTO_TEST_CASE(TestStationTransportMask)
{
    Station s(1, Point{.x = 0, .y = 0});
    BOOST_CHECK_EQUAL(s.getTransportMask(), Taxi);

    s.addTransport(Bus);
    BOOST_CHECK_EQUAL(s.getTransportMask(), Taxi | Bus);

    s.addTransport(Boat);
    BOOST_CHECK_EQUAL(s.getTransportMask(), Taxi | Bus | Boat);

    s.addTransport(Bus);   // ajout déjà présent : le masque ne change pas
    BOOST_CHECK_EQUAL(s.getTransportMask(), Taxi | Bus | Boat);
}