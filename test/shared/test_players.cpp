#define BOOST_TEST_MODULE PlayersTest
#define BOOST_TEST_DYN_LINK
#include <boost/test/unit_test.hpp>

#include <memory>
#include <vector>
#include <utility>
#include "state.h"

using namespace ::state;

// ---------- Player (testé à travers Detective) ----------

BOOST_AUTO_TEST_CASE(TestPlayerInitialState)
{
  Detective d("rouge");
  BOOST_CHECK_EQUAL(d.getColor(), "rouge");
  BOOST_CHECK_EQUAL(d.getCurrentStationId(), 0);
}

BOOST_AUTO_TEST_CASE(TestPlayerSetters)
{
  Detective d("rouge");
  d.setColor("bleu");
  d.setCurrentStationId(13);
  BOOST_CHECK_EQUAL(d.getColor(), "bleu");
  BOOST_CHECK_EQUAL(d.getCurrentStationId(), 13);
  BOOST_CHECK_EQUAL(d.getCurrentStationId(), 13);
}

BOOST_AUTO_TEST_CASE(TestPlayerMakeMove)
{
  Detective d("rouge");
  BOOST_CHECK(d.makeMove(14, TaxiTicket));
  BOOST_CHECK_EQUAL(d.getCurrentStationId(), 14);
}

// ---------- Detective ----------

BOOST_AUTO_TEST_CASE(TestDetectiveStartTickets)
{
  Detective d("rouge");
  BOOST_CHECK((d.getNbOfTickets(TaxiTicket) > 0));
  BOOST_CHECK((d.getNbOfTickets(BusTicket) > 0));
  BOOST_CHECK((d.getNbOfTickets(TrainTicket) > 0));
  BOOST_CHECK(!(d.getNbOfTickets(BlackTicket) > 0));   // un détective n'a pas de Black Ticket
}

BOOST_AUTO_TEST_CASE(TestDetectiveUsesAllTrainTickets)
{
  Detective d("rouge");
  for (int i = 0; i < 4; i++) {             // 4 tickets métro au départ
    BOOST_CHECK((d.getNbOfTickets(TrainTicket) > 0));
    d.useTransportTicket(TrainTicket);
  }
  BOOST_CHECK(!(d.getNbOfTickets(TrainTicket) > 0));   // plus aucun
  BOOST_CHECK((d.getNbOfTickets(TaxiTicket) > 0));     // les autres ne sont pas touchés
}

BOOST_AUTO_TEST_CASE(TestDetectiveTicketsNeverNegative)
{
  Detective d("rouge");
  for (int i = 0; i < 10; i++) d.useTransportTicket(TrainTicket);  // plus que 4
  BOOST_CHECK(!(d.getNbOfTickets(TrainTicket) > 0));
}

// ---------- MrX ----------

BOOST_AUTO_TEST_CASE(TestMrXStartTickets)
{
  MrX x("noir");
  BOOST_CHECK((x.getNbOfTickets(BlackTicket) > 0));
  BOOST_CHECK(x.hasDoubleTicket());
}

BOOST_AUTO_TEST_CASE(TestMrXBlackTickets)
{
  MrX x("noir");
  for (int i = 0; i < 5; i++) {             // 5 Black Tickets au départ
    BOOST_CHECK((x.getNbOfTickets(BlackTicket) > 0));
    x.useTransportTicket(BlackTicket);
  }
  BOOST_CHECK(!(x.getNbOfTickets(BlackTicket) > 0));
}

BOOST_AUTO_TEST_CASE(TestMrXNormalTicketsDontUseBlack)
{
  MrX x("noir");
  for (int i = 0; i < 10; i++) x.useTransportTicket(TaxiTicket);  // pioche commune
  BOOST_CHECK((x.getNbOfTickets(BlackTicket) > 0));          // aucun Black Ticket consommé
}

BOOST_AUTO_TEST_CASE(TestMrXDoubleTickets)
{
  MrX x("noir");
  x.use_double_ticket();
  BOOST_CHECK(x.hasDoubleTicket());         // il en reste 1
  x.use_double_ticket();
  BOOST_CHECK(!x.hasDoubleTicket());        // plus aucun
  x.use_double_ticket();                    // ne doit pas planter ni passer en négatif
  BOOST_CHECK(!x.hasDoubleTicket());
}

BOOST_AUTO_TEST_CASE(TestMrXHistory)
{
  MrX x("noir");
  BOOST_CHECK(x.getHistory().empty());      // rien au départ

  x.makeMove(46, TaxiTicket);
  x.makeMove(79, BlackTicket);

  std::vector<std::pair<int, Ticket>> h = x.getHistory();
  BOOST_REQUIRE_EQUAL(h.size(), 2u);
  BOOST_CHECK_EQUAL(h[0].first, 46);        // station du 1er déplacement
  BOOST_CHECK(h[0].second == TaxiTicket);
  BOOST_CHECK_EQUAL(h[1].first, 79);        // station du 2e déplacement
  BOOST_CHECK(h[1].second == BlackTicket);
}

// ---------- Polymorphisme (le "virtual") ----------

BOOST_AUTO_TEST_CASE(TestPolymorphismThroughPlayerPointer)
{
  std::unique_ptr<Player> p = std::make_unique<MrX>("noir");
  for (int i = 0; i < 5; i++) p->useTransportTicket(BlackTicket);   // appelle la version de MrX

  MrX* x = dynamic_cast<MrX*>(p.get());
  BOOST_REQUIRE(x != nullptr);
  BOOST_CHECK(!(x->getNbOfTickets(BlackTicket) > 0));        // prouve que MrX::useTransportTicket a été appelé
}

BOOST_AUTO_TEST_CASE(TestDetectiveBusAndBlackTickets)
{
  Detective d("vert");
  for (int i = 0; i < 8; i++) d.useTransportTicket(BusTicket);   // 8 tickets bus au départ
  BOOST_CHECK(!(d.getNbOfTickets(BusTicket) > 0));
  d.useTransportTicket(BusTicket);
  BOOST_CHECK(!(d.getNbOfTickets(BusTicket) > 0));

  d.useTransportTicket(BlackTicket);       // un détective ne peut pas l'utiliser : rien ne change
  BOOST_CHECK((d.getNbOfTickets(TaxiTicket) > 0));
  BOOST_CHECK((d.getNbOfTickets(TrainTicket) > 0));
}

BOOST_AUTO_TEST_CASE(TestDetectiveUsesAllTaxiTickets)
{
  Detective d("vert");
  for (int i = 0; i < 11; ++i) {
    BOOST_REQUIRE((d.getNbOfTickets(TaxiTicket) > 0));
    d.useTransportTicket(TaxiTicket);
  }

  BOOST_CHECK(!(d.getNbOfTickets(TaxiTicket) > 0));
  d.useTransportTicket(TaxiTicket);
  BOOST_CHECK(!(d.getNbOfTickets(TaxiTicket) > 0));
}

BOOST_AUTO_TEST_CASE(TestMrXDoubleTicketCounter)
{
  MrX x("noir");
  BOOST_CHECK_EQUAL(x.getNbDoubleTicket(), 2);
  x.use_double_ticket();
  BOOST_CHECK_EQUAL(x.getNbDoubleTicket(), 1);
  x.use_double_ticket();
  x.use_double_ticket();                    // ne passe pas sous 0
  BOOST_CHECK_EQUAL(x.getNbDoubleTicket(), 0);
}

BOOST_AUTO_TEST_CASE(TestMrXTicketCounters)
{
  MrX x("noir");
  BOOST_CHECK_EQUAL(x.getNbOfTickets(BlackTicket), 5);
  x.useTransportTicket(BlackTicket);
  BOOST_CHECK_EQUAL(x.getNbOfTickets(BlackTicket), 4);

  // taxi, bus et métro : pioche commune, le compteur reste à 1
  x.useTransportTicket(TaxiTicket);
  BOOST_CHECK_EQUAL(x.getNbOfTickets(TaxiTicket), 1);
  BOOST_CHECK_EQUAL(x.getNbOfTickets(BusTicket), 1);
  BOOST_CHECK_EQUAL(x.getNbOfTickets(TrainTicket), 1);

  BOOST_CHECK_EQUAL(x.getNbOfTickets(static_cast<Ticket>(99)), -1);   // ticket inconnu
}

BOOST_AUTO_TEST_CASE(TestMrXLastKnownStation)
{
  MrX x("noir");
  BOOST_CHECK_EQUAL(x.getLastKnownStationId(), 0);   // jamais vu
  x.setLastKnownStationId(42);
  BOOST_CHECK_EQUAL(x.getLastKnownStationId(), 42);
}