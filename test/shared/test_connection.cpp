#ifndef BOOST_TEST_MODULE
#define BOOST_TEST_MODULE SharedTest
#endif
#ifndef BOOST_TEST_DYN_LINK
#define BOOST_TEST_DYN_LINK
#endif

#include <boost/test/unit_test.hpp>

#include "../../src/shared/state/Connection.h"
#include "state.h"

using namespace ::state;

BOOST_AUTO_TEST_CASE(TestConnectionDefaultConstructor)
{
    const Connection c;
    BOOST_CHECK(c.getTransport() == Transport::Taxi);
}

BOOST_AUTO_TEST_CASE(TestConnectionAllTransports)
{
    const Connection taxi(Transport::Taxi);
    const Connection bus(Transport::Bus);
    const Connection train(Transport::Train);
    const Connection boat(Transport::Boat);

    BOOST_CHECK(taxi.getTransport() == Transport::Taxi);
    BOOST_CHECK(bus.getTransport() == Transport::Bus);
    BOOST_CHECK(train.getTransport() == Transport::Train);
    BOOST_CHECK(boat.getTransport() == Transport::Boat);
}

BOOST_AUTO_TEST_CASE(TestConnectionDistinct)
{
    const Connection a(Transport::Taxi);
    const Connection b(Transport::Bus);
    BOOST_CHECK(a.getTransport() != b.getTransport());
}