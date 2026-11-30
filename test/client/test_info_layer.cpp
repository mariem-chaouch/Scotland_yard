#include <boost/test/unit_test.hpp>
#include "state.h"

#include "../../src/client/render/InfoLayer.h"

using namespace render;

BOOST_AUTO_TEST_CASE(TestInfoLayerConstruction)
{
  state::GameState gameState;
  InfoLayer layer(gameState);

  BOOST_CHECK(true);
}

BOOST_AUTO_TEST_CASE(TestInfoLayerInitialization)
{
  state::GameState gameState;
  InfoLayer layer(gameState);
  BOOST_CHECK_NO_THROW(layer.init());
}