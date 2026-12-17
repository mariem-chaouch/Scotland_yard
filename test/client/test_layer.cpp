#include <boost/test/unit_test.hpp>
#include "../../src/client/render/Layer.h"
#include "../../src/shared/state/GameState.h"

using namespace render;

class TestLayer : public Layer
{
public:
  explicit TestLayer(const state::GameState& gameState) : Layer(gameState) {}

  bool initialized = false;

  void init() override
  {
    initialized = true;
  }

  void draw(sf::RenderTarget& target) override
  {
  }
};

BOOST_AUTO_TEST_CASE(TestLayerConstruction)
{
  state::GameState gameState;
  TestLayer layer(gameState);

  BOOST_CHECK_EQUAL(layer.initialized, false);
}

BOOST_AUTO_TEST_CASE(TestLayerInitialization)
{
  state::GameState gameState;
  TestLayer layer(gameState);

  layer.init();

  BOOST_CHECK_EQUAL(layer.initialized, true);
}
