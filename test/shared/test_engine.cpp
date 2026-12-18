#include <filesystem>
#include <fstream>
#include <boost/test/unit_test.hpp>

#include <memory>
#include "state.h"
#include "engine.h"

using namespace ::state;
using namespace ::engine;

// Tour 0 : chaque joueur se place, à son tour, avec une StartCommand
static void placeAll(Engine& engine) {
  engine.init();
  const int starts[] = { 50, 13, 26, 29, 34 };      // Mister X, puis les 4 détectives
  for (int i = 0; i < 5; i++) {
    engine.addCommand(std::make_unique<StartCommand>(i, starts[i]));
    engine.update();
  }
}

static int stationOf(Engine& engine, int player) {
  return engine.getState().getPlayers()[player]->getCurrentStationId();
}

// Petite classe fille uniquement pour exposer les setters protected de Command
class DummyCommand : public Command {
public:
  DummyCommand() : Command() {}
  bool execute(Engine*) override { return true; }
  Json::Value serialize() const override { return Json::Value(); }

  using Command::setPlayerId;
  using Command::setCommandType;
};

BOOST_AUTO_TEST_CASE(TestPlacementTurnZero)
{
  Engine engine;
  placeAll(engine);

  BOOST_CHECK_EQUAL(stationOf(engine, 0), 50);
  BOOST_CHECK_EQUAL(stationOf(engine, 1), 13);
  BOOST_CHECK_EQUAL(stationOf(engine, 4), 34);
  BOOST_CHECK_EQUAL(engine.getState().getTurn(), 1);          // placement fini → tour 1
  BOOST_CHECK_EQUAL(engine.getCurrentPlayerIndex(), 0);       // Mister X commence
  BOOST_CHECK(!engine.getState().getBoard().isStationTaken(50));
  BOOST_CHECK(engine.getState().getBoard().isStationTaken(13)); 
  BOOST_CHECK_EQUAL(engine.getRecord().size(), 5u);           // 5 StartCommand notées
  BOOST_CHECK_EQUAL(engine.getRecord()[0]["turn"].asInt(), 0);
}

BOOST_AUTO_TEST_CASE(TestStartOnTakenStationRefused)
{
  Engine engine;
  engine.init();
  engine.addCommand(std::make_unique<StartCommand>(0, 50));
  engine.update();
  engine.addCommand(std::make_unique<StartCommand>(1, 50));   // déjà prise
  engine.update();

  BOOST_CHECK_EQUAL(stationOf(engine, 1), 0);                 // le détective n'est pas placé
  BOOST_CHECK_EQUAL(engine.getCurrentPlayerIndex(), 1);       // c'est toujours à lui
}

BOOST_AUTO_TEST_CASE(TestWrongPlayerIgnored)
{
  Engine engine;
  placeAll(engine);
  engine.addCommand(std::make_unique<MoveCommand>(1, 14, TaxiTicket));  // c'est au tour de Mister X
  engine.update();

  BOOST_CHECK_EQUAL(stationOf(engine, 1), 13);                // le détective n'a pas bougé
  BOOST_CHECK_EQUAL(engine.getRecord().size(), 5u);           // rien de noté
}

BOOST_AUTO_TEST_CASE(TestIllegalMoveRefused)
{
  Engine engine;
  placeAll(engine);
  engine.addCommand(std::make_unique<MoveCommand>(0, 1, TaxiTicket));   // 50-1 : pas reliées
  engine.update();

  BOOST_CHECK_EQUAL(stationOf(engine, 0), 50);
  BOOST_CHECK_EQUAL(engine.getCurrentPlayerIndex(), 0);       // toujours à Mister X
}

BOOST_AUTO_TEST_CASE(TestPassRefusedWhenCanMove)
{
  Engine engine;
  placeAll(engine);
  engine.addCommand(std::make_unique<PassCommand>(0));        // Mister X peut bouger
  engine.update();

  BOOST_CHECK_EQUAL(engine.getCurrentPlayerIndex(), 0);       // il ne peut pas passer
}

BOOST_AUTO_TEST_CASE(TestFullRound)
{
  Engine engine;
  placeAll(engine);
  engine.addCommand(std::make_unique<MoveCommand>(0, 49, TaxiTicket));
  engine.addCommand(std::make_unique<MoveCommand>(1, 14, TaxiTicket));
  engine.addCommand(std::make_unique<MoveCommand>(2, 27, TaxiTicket));
  engine.addCommand(std::make_unique<MoveCommand>(3, 41, TaxiTicket));
  engine.addCommand(std::make_unique<MoveCommand>(4, 47, TaxiTicket));
  engine.update();

  BOOST_CHECK_EQUAL(stationOf(engine, 0), 49);
  BOOST_CHECK_EQUAL(stationOf(engine, 4), 47);
  BOOST_CHECK_EQUAL(engine.getState().getTurn(), 2);          // tout le monde a joué
  BOOST_CHECK_EQUAL(engine.getCurrentPlayerIndex(), 0);

  // taken suit les déplacements des détectives, jamais celui de Mister X
  BOOST_CHECK(!engine.getState().getBoard().isStationTaken(49));   // Mr X ne marque pas sa case
  BOOST_CHECK(!engine.getState().getBoard().isStationTaken(13));   // libérée par le détective 1
  BOOST_CHECK(engine.getState().getBoard().isStationTaken(14));    // occupée par le détective 1
  BOOST_CHECK(engine.getState().getBoard().isStationTaken(27));    // occupée par le détective 2

  // l'historique : 5 placements + 5 déplacements, avec le bon tour
  BOOST_CHECK_EQUAL(engine.getRecord().size(), 10u);
  BOOST_CHECK_EQUAL(engine.getRecord()[5]["turn"].asInt(), 1);
  BOOST_CHECK_EQUAL(engine.getRecord()[5]["destination"].asInt(), 49);
}

BOOST_AUTO_TEST_CASE(TestDoubleMoveTurnThreeToFive)
{
  Engine engine;
  placeAll(engine);
  engine.getState().setTurn(3);                               // tour d'apparition

  engine.addCommand(std::make_unique<DoubleMoveCommand>(0, 49, TaxiTicket, 66, TaxiTicket));
  engine.update();

  BOOST_CHECK_EQUAL(stationOf(engine, 0), 66);                // les deux déplacements sont joués
  BOOST_CHECK_EQUAL(engine.getState().getTurn(), 4);          // le Coup double compte 2 tours
  BOOST_CHECK_EQUAL(engine.getCurrentPlayerIndex(), 1);       // au tour des détectives

  MrX* mrx = dynamic_cast<MrX*>(engine.getState().getPlayers()[0]);
  BOOST_REQUIRE(mrx != nullptr);
  BOOST_CHECK_EQUAL(mrx->getLastKnownStationId(), 49);        // révélé au 1er coup (tour 3)
  BOOST_CHECK(mrx->hasDoubleTicket());                        // il lui en reste 1 sur 2
  BOOST_CHECK_EQUAL(engine.getRecord()[5]["turn"].asInt(), 3);// noté au tour où il a commencé

  engine.addCommand(std::make_unique<MoveCommand>(1, 14, TaxiTicket));
  engine.addCommand(std::make_unique<MoveCommand>(2, 27, TaxiTicket));
  engine.addCommand(std::make_unique<MoveCommand>(3, 41, TaxiTicket));
  engine.addCommand(std::make_unique<MoveCommand>(4, 47, TaxiTicket));
  engine.update();

  BOOST_CHECK_EQUAL(engine.getState().getTurn(), 5);          // Mister X rejoue au tour 5
  BOOST_CHECK_EQUAL(engine.getCurrentPlayerIndex(), 0);
}
BOOST_AUTO_TEST_CASE(TestNoMoveAfterGameOver)
{
  Engine engine;
  placeAll(engine);
  engine.getState().setTurn(25);                              // après le dernier tour : partie finie

  engine.addCommand(std::make_unique<MoveCommand>(0, 49, TaxiTicket));
  engine.update();

  BOOST_CHECK_EQUAL(stationOf(engine, 0), 50);                // Mister X n'a pas bougé
  BOOST_CHECK_EQUAL(engine.getRecord().size(), 5u);           // seulement les 5 placements
}
BOOST_AUTO_TEST_CASE(TestCommandGetters)
{
  MoveCommand move(2, 14, TaxiTicket);
  BOOST_CHECK_EQUAL(move.getPlayerId(), 2);
  BOOST_CHECK(move.getCommandType() == MOVE);

  DummyCommand dummy;
  BOOST_CHECK_EQUAL(dummy.getPlayerId(), 0);
  BOOST_CHECK(dummy.getCommandType() == MOVE);

  dummy.setPlayerId(3);
  BOOST_CHECK_EQUAL(dummy.getPlayerId(), 3);
  dummy.setCommandType(PASS);
  BOOST_CHECK(dummy.getCommandType() == PASS);

  StartCommand start(0, 50);
  BOOST_CHECK(start.getCommandType() == START);
  BOOST_CHECK_EQUAL(start.serialize()["station"].asInt(), 50);

  PassCommand pass(1);
  BOOST_CHECK(pass.getCommandType() == PASS);
  BOOST_CHECK_EQUAL(pass.serialize()["player"].asInt(), 1);
}

BOOST_AUTO_TEST_CASE(TestDetectiveCanCaptureMrX)
{
  Engine engine;
  placeAll(engine);
  engine.addCommand(std::make_unique<MoveCommand>(0, 49, TaxiTicket));  // Mr X : 50 → 49
  engine.update();

  engine.getState().getPlayers()[1]->setCurrentStationId(50);           // détective 1 juste à côté
  BOOST_CHECK(Rules::isLegalMove(engine.getState(), 1, 49, TaxiTicket)); // il peut l'attraper
}
BOOST_AUTO_TEST_CASE(TestDoubleMoveRefused)
{
  Engine engine;
  placeAll(engine);                                           // Mr X en 50

  // 50 → 49 est possible, mais 49 → 1 n'existe pas : tout le coup double est refusé
  engine.addCommand(std::make_unique<DoubleMoveCommand>(0, 49, TaxiTicket, 1, TaxiTicket));
  engine.update();

  BOOST_CHECK_EQUAL(stationOf(engine, 0), 50);                // Mr X n'a même pas fait le 1er coup
  BOOST_CHECK_EQUAL(engine.getCurrentPlayerIndex(), 0);       // c'est toujours à lui
  BOOST_CHECK_EQUAL(engine.getState().getTurn(), 1);          // le tour n'a pas avancé
  BOOST_CHECK_EQUAL(engine.getRecord().size(), 5u);           // rien de noté
}
/* vim: set sw=2 sts=2 et : */

BOOST_AUTO_TEST_CASE(TestPassCommandExecute)
{
  Engine engine;
  engine.init();                                       // tour 0

  PassCommand atTurnZero(1);
  BOOST_CHECK(!atTurnZero.execute(&engine));           // l.26 : pas de passe au tour 0

  placeAll(engine);                                    // tour 1

  PassCommand unknown(99);
  BOOST_CHECK(!unknown.execute(&engine));              // l.22 : joueur inexistant
  PassCommand negative(-1);
  BOOST_CHECK(!negative.execute(&engine));

  PassCommand mrx(0);
  BOOST_CHECK(!mrx.execute(&engine));                  // Mister X ne passe jamais

  PassCommand detectiveFree(1);
  BOOST_CHECK(!detectiveFree.execute(&engine));        // l.36-37 : il peut bouger, refusé

  engine.getState().getPlayers()[1]->setCurrentStationId(0);  // plus aucun coup possible
  PassCommand detectiveBlocked(1);
  BOOST_CHECK(detectiveBlocked.execute(&engine));      // l.36-37 : il peut passer
}

BOOST_AUTO_TEST_CASE(TestDoubleMoveExecuteIllegal)
{
  Engine engine;
  placeAll(engine);
  engine.getState().setTurn(3);

  DoubleMoveCommand badFirst(0, 1, TaxiTicket, 66, TaxiTicket);   // 50-1 pas reliées
  BOOST_CHECK(!badFirst.execute(&engine));
  BOOST_CHECK_EQUAL(stationOf(engine, 0), 50);
  BOOST_CHECK_EQUAL(engine.getState().getTurn(), 3);
}

BOOST_AUTO_TEST_CASE(TestDoubleMoveWithBlackTickets)
{
  Engine engine;
  placeAll(engine);                                           // Mister X en 50, tour 1
  MrX* mrx = dynamic_cast<MrX*>(engine.getState().getPlayers()[0]);
  BOOST_REQUIRE(mrx != nullptr);

  engine.addCommand(std::make_unique<DoubleMoveCommand>(0, 49, BlackTicket, 66, BlackTicket));
  engine.update();

  BOOST_CHECK_EQUAL(stationOf(engine, 0), 66);
  BOOST_CHECK_EQUAL(mrx->getNbOfTickets(BlackTicket), 3);     // 5 - 2
  BOOST_CHECK_EQUAL(mrx->getNbDoubleTicket(), 1);            // 2 - 1

  auto history = mrx->getHistory();
  BOOST_REQUIRE_EQUAL(history.size(), 2u);                    // un coup double = 2 entrées
  BOOST_CHECK(history[0].second == BlackTicket);
  BOOST_CHECK(history[1].second == BlackTicket);
}

BOOST_AUTO_TEST_CASE(TestDoubleMoveRecord)
{
  Engine engine;
  placeAll(engine);
  engine.addCommand(std::make_unique<DoubleMoveCommand>(0, 49, TaxiTicket, 66, TaxiTicket));
  engine.update();

  BOOST_REQUIRE_EQUAL(engine.getRecord().size(), 6u);         // 5 placements + 1 coup double
  const auto entry = engine.getRecord()[5];
  BOOST_CHECK_EQUAL(entry["type"].asInt(), (int) DOUBLE_MOVE);
  BOOST_CHECK_EQUAL(entry["player"].asInt(), 0);
  BOOST_CHECK_EQUAL(entry["first"]["destination"].asInt(), 49);
  BOOST_CHECK_EQUAL(entry["second"]["destination"].asInt(), 66);
}

BOOST_AUTO_TEST_CASE(TestDoubleMoveCommandGetters)
{
  DoubleMoveCommand dm(0, 49, TaxiTicket, 66, BusTicket);
  BOOST_CHECK(dm.getCommandType() == DOUBLE_MOVE);
  BOOST_CHECK_EQUAL(dm.getPlayerId(), 0);
  BOOST_CHECK_EQUAL(dm.serialize()["player"].asInt(), 0);
}

BOOST_AUTO_TEST_CASE(TestDoubleMoveRevealOnSecondMove)
{
  Engine engine;
  placeAll(engine);
  engine.getState().setTurn(2);                               // 1er coup au tour 2, 2e au tour 3 (révélation)

  engine.addCommand(std::make_unique<DoubleMoveCommand>(0, 49, TaxiTicket, 66, TaxiTicket));
  engine.update();

  MrX* mrx = dynamic_cast<MrX*>(engine.getState().getPlayers()[0]);
  BOOST_REQUIRE(mrx != nullptr);
  BOOST_CHECK_EQUAL(mrx->getLastKnownStationId(), 66);        // révélé à la fin du 2e coup
}

BOOST_AUTO_TEST_CASE(TestCaptureBreaksQueueAndInitResetsBoard)
{
  Engine engine;
  placeAll(engine);

  // Mr X va en 49, puis on place le détective 1 juste à côté en 50
  engine.addCommand(std::make_unique<MoveCommand>(0, 49, TaxiTicket));
  engine.update();
  engine.getState().getPlayers()[1]->setCurrentStationId(50);

  // Détective 1 capture Mr X en 49 ; la commande suivante du détective 2 est coupée par le break
  engine.addCommand(std::make_unique<MoveCommand>(1, 49, TaxiTicket));
  engine.addCommand(std::make_unique<MoveCommand>(2, 27, TaxiTicket));
  engine.update();

  BOOST_CHECK(Rules::isGameOver(engine.getState()));
  BOOST_CHECK_EQUAL(stationOf(engine, 1), 49);
  BOOST_CHECK_EQUAL(stationOf(engine, 2), 26); // n'a pas joué

  // Réinitialisation en cours de partie : libère les cases prises et vide l'historique
  engine.init();
  BOOST_CHECK_EQUAL(engine.getState().getTurn(), 0);
  BOOST_CHECK(!engine.getState().getBoard().isStationTaken(49));
  BOOST_CHECK(engine.getRecord().empty());
}

BOOST_AUTO_TEST_CASE(TestReInitClearsBoardAndRecord)
{
  Engine engine;
  placeAll(engine); // place les joueurs (stations != 0)
  BOOST_REQUIRE(engine.getState().getBoard().isStationTaken(13));

  engine.init();    // réinitialise en cours de partie -> couvre la ligne rouge
  BOOST_CHECK(!engine.getState().getBoard().isStationTaken(13));
  BOOST_CHECK_EQUAL(stationOf(engine, 0), 0);
  BOOST_CHECK(engine.getRecord().empty());
}

// La sauvegarde automatique n'a lieu qu'à la fin du tour
BOOST_AUTO_TEST_CASE(TestAutoSaveEndOfRound) {
  const std::string path = "test_autosave.json";
  std::remove(path.c_str());

  engine::Engine engine;
  engine.init();
  engine.setRecordPath(path);
  const int nb = static_cast<int>(engine.getState().getPlayers().size());
  const std::vector<int> starts = engine::Rules::drawStartStations(nb, 42);

  // Tous les joueurs sauf le dernier : le tour n'est pas fini
  for (int i = 0; i < nb - 1; i++) {
    engine.addCommand(std::make_unique<engine::StartCommand>(i, starts[i]));
    engine.update();
  }
  BOOST_CHECK(!std::ifstream(path).good());

  // Le dernier joueur termine le tour : le fichier est écrit
  engine.addCommand(std::make_unique<engine::StartCommand>(nb - 1, starts[nb - 1]));
  engine.update();

  std::ifstream file(path);
  BOOST_REQUIRE(file.good());
  Json::Value loaded;
  file >> loaded;
  BOOST_CHECK_EQUAL(static_cast<int>(loaded.size()), nb);
  file.close();
  std::remove(path.c_str());
}

// Un coup refusé n'est pas enregistré
BOOST_AUTO_TEST_CASE(TestRefusedCommandNotRecorded) {
  engine::Engine engine;
  engine.init();
  engine.addCommand(std::make_unique<engine::PassCommand>(0));   // interdit au tour 0
  engine.update();
  BOOST_CHECK_EQUAL(static_cast<int>(engine.getRecord().size()), 0);
}

// Un Coup double contient ses deux déplacements
BOOST_AUTO_TEST_CASE(TestSerializeDoubleMove) {
  const engine::DoubleMoveCommand command(0, 10, state::TaxiTicket, 20, state::BusTicket);
  const Json::Value v = command.serialize();

  BOOST_CHECK_EQUAL(v["type"].asInt(), static_cast<int>(engine::DOUBLE_MOVE));
  BOOST_CHECK_EQUAL(v["first"]["destination"].asInt(), 10);
  BOOST_CHECK_EQUAL(v["second"]["destination"].asInt(), 20);
  BOOST_CHECK_EQUAL(v["second"]["ticket"].asInt(), static_cast<int>(state::BusTicket));
}

BOOST_AUTO_TEST_CASE(TestLoadRecordRoundTrip)
{
  const std::string path = "test_load.json";
  const std::string autoSave = "test_load_autosave.json";
  std::remove(autoSave.c_str());

  Engine source;
  placeAll(source);
  source.addCommand(std::make_unique<DoubleMoveCommand>(0, 49, TaxiTicket, 66, TaxiTicket));
  source.addCommand(std::make_unique<MoveCommand>(1, 14, TaxiTicket));
  source.update();
  BOOST_REQUIRE(source.saveRecord(path));

  Engine loaded;
  loaded.setRecordPath(autoSave);
  BOOST_REQUIRE(loaded.loadRecord(path));

  BOOST_CHECK(loaded.getRecord() == source.getRecord());
  BOOST_CHECK_EQUAL(stationOf(loaded, 0), 66);
  BOOST_CHECK_EQUAL(stationOf(loaded, 1), 14);
  BOOST_CHECK_EQUAL(loaded.getState().getTurn(), source.getState().getTurn());
  BOOST_CHECK_EQUAL(loaded.getCurrentPlayerIndex(), 2);
  BOOST_CHECK(!std::filesystem::exists(autoSave));    // rien écrit pendant le rejeu
  std::remove(path.c_str());
}

BOOST_AUTO_TEST_CASE(TestLoadRecordUnreadableKeepsGame)
{
  const std::string path = "test_unreadable.json";
  std::remove(path.c_str());
  Engine engine;
  placeAll(engine);

  BOOST_CHECK(!engine.loadRecord(path));              // fichier absent
  for (const char* content : {"pas du json", "{}", "[]"}) {
    std::ofstream(path) << content;
    BOOST_CHECK(!engine.loadRecord(path));
  }
  BOOST_CHECK_EQUAL(engine.getRecord().size(), 5u);   // partie intacte
  std::remove(path.c_str());
}

BOOST_AUTO_TEST_CASE(TestLoadRecordInvalidEntryResets)
{
  const std::string path = "test_invalid.json";
  const char* contents[] = {
    R"([{"type": 999, "player": 0}])",                 // type inconnu
    R"([{"type": "abc", "player": 0}])",               // mauvais type de champ
    R"([42])"                                          // entrée qui n'est pas un objet
  };

  for (const char* content : contents) {
    Engine engine;
    placeAll(engine);
    std::ofstream(path) << content;
    BOOST_CHECK(!engine.loadRecord(path));
    BOOST_CHECK(engine.getRecord().empty());
    BOOST_CHECK_EQUAL(engine.getState().getTurn(), 0);
  }

  // Format correct mais coup refusé : deux joueurs sur la même station
  Json::Value record(Json::arrayValue);
  record.append(StartCommand(0, 50).serialize());
  record.append(StartCommand(1, 50).serialize());
  std::ofstream(path) << record;

  Engine engine;
  BOOST_CHECK(!engine.loadRecord(path));
  BOOST_CHECK(engine.getRecord().empty());
  std::remove(path.c_str());
}

BOOST_AUTO_TEST_CASE(TestSaveRecordFails)
{
  Engine engine;
  placeAll(engine);
  BOOST_CHECK(!engine.saveRecord("dossier_inexistant/record.json"));
}

BOOST_AUTO_TEST_CASE(TestDescribe)
{
  BOOST_CHECK_EQUAL(Engine::describe(NOT_CONNECTED), "These stations are not connected");
  BOOST_CHECK_EQUAL(Engine::describe(NOT_MRX), "Only Mister X can double move");
  BOOST_CHECK_EQUAL(Engine::describe(MOVE_ALLOWED), "Unknown move error");
}

