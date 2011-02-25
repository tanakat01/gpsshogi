#include "featureSet.h"
#include "osl/move_probability/featureSet.h"
#include "osl/progress/ml/newProgress.h"
#include "osl/record/csaString.h"
#include "osl/record/csaRecord.h"
#include "osl/apply_move/applyMove.h"
#include "osl/oslConfig.h"
#include "gtest/gtest.h"
#include <boost/foreach.hpp>
#include <fstream>
#include <iostream>

using namespace osl;
struct FeatureSetTest : public testing::Test
{
};

using gpsshogi::StateInfo;
using gpsshogi::PredictionModelLight;
TEST_F(FeatureSetTest, initialize)
{
  gpsshogi::StandardFeatureSet feature_set;
  std::valarray<double> weights;
  std::string filename = osl::OslConfig::home();
  filename += "/data/move-order";
  feature_set.load(filename.c_str(), weights);
  /* const osl::move_probability::StandardFeatureSet& osl_feature_set
     = */ osl::move_probability::StandardFeatureSet::instance();
}

using gpsshogi::StateInfo;
TEST_F(FeatureSetTest, testPass)
{
  osl::OslConfig::setUp();
  gpsshogi::StandardFeatureSet feature_set;
  std::valarray<double> weights;
  std::string filename = osl::OslConfig::home();
  filename += "/data/move-order";
  feature_set.load(filename.c_str(), weights);
  const osl::move_probability::StandardFeatureSet& osl_feature_set
    = osl::move_probability::StandardFeatureSet::instance();

  NumEffectState state;
  const Move pass_b = Move::PASS(BLACK);
  const Move pass_w = Move::PASS(WHITE);
  ApplyMoveOfTurn::doMove(state, pass_b);
  ApplyMoveOfTurn::doMove(state, pass_w);

  vector<osl::Move> moves;
  moves.push_back(pass_b);
  moves.push_back(pass_w);
  MoveStack history;
  history.push(pass_b);
  history.push(pass_w);

  gpsshogi::StateInfo info(state, moves, 1);
  typedef osl::progress::ml::NewProgress progress_t;
  progress_t progress(state);
  osl::move_probability::StateInfo osl_info(state, progress.progress16(),
					    history, info.threatmate_move);

  MoveLogProbVector a, b;
  feature_set.generateLogProb(info, a, weights);
  osl_feature_set.generateLogProb(osl_info, b);
  ASSERT_EQ(a, b);
}

using gpsshogi::StateInfo;
TEST_F(FeatureSetTest, generateLogProb)
{
  osl::OslConfig::setUp();
  gpsshogi::StandardFeatureSet feature_set;
  std::valarray<double> weights, tweights;
  std::string filename = osl::OslConfig::home();
  filename += "/data/move-order";
  feature_set.load(filename.c_str(), weights);
  {
    std::string tfilename = osl::OslConfig::home();
    tfilename += "/data/move-tactical.txt";
    const int tactical_dimension = 8*4;
    tweights.resize(tactical_dimension);
    std::ifstream is(tfilename.c_str());
    for (int i=0; i<tactical_dimension; ++i)
      is >> tweights[i];
    ASSERT_TRUE(is);
  }
  const osl::move_probability::StandardFeatureSet& osl_feature_set
    = osl::move_probability::StandardFeatureSet::instance();
  std::ifstream ifs(OslConfig::testCsaFile("FILES"));
  ASSERT_TRUE(ifs);
  std::string csafilename;
  int i=0;
  while((ifs >> csafilename) && csafilename != "" && ++i<128){
    record::Record record=CsaFile(OslConfig::testCsaFile(csafilename)).getRecord();
    NumEffectState state(record.getInitialState());
    vector<osl::Move> moves=record.getMoves();
    gpsshogi::StateInfo info(state, moves, -1);
    info.use_adhoc_adjust = true;
    typedef osl::progress::ml::NewProgress progress_t;
    progress_t progress(state);
    MoveStack history;
    osl::move_probability::StateInfo osl_info(state, progress.progress16(), 
					      history, info.threatmate_move);
    for (size_t i=0; i<moves.size(); i++) {
      ASSERT_EQ(info.progress8(), osl_info.progress8());
      ASSERT_TRUE(info.pin_by_opposing_sliders == osl_info.pin_by_opposing_sliders);
      ASSERT_TRUE(info.threatened == osl_info.threatened);
      ASSERT_TRUE(info.long_attack_cache == osl_info.long_attack_cache)
	<< state << info.threatmate_move << "\n";
      for (int y=1; y<=9; ++y) {
	for (int x=1; x<=9; ++x) {
	  Square square(x,y);
	  ASSERT_TRUE(info.pattern_cache[square.index()]
		      == osl_info.pattern_cache[square.index()]);
	}
      }
      ASSERT_TRUE(info.last_add_effect == osl_info.last_add_effect);
      MoveLogProbVector a, b;
      feature_set.generateLogProb(info, a, weights);
      osl_feature_set.generateLogProb(osl_info, b);
      ASSERT_EQ(a, b) << state << info.threatmate_move << "\n";

      BOOST_FOREACH (MoveLogProb move, a) {
	gpsshogi::index_list_t dummy;
	double sum = feature_set.matchLight(info, move.move(), dummy, weights);
	ASSERT_NEAR(sum,
		    osl_feature_set.matchLight(osl_info, move.move()),
		    0.001);
	if (move.move().capturePtype() != PTYPE_EMPTY) {
	  ASSERT_EQ(PredictionModelLight::logProbTakeBack(info, sum, tweights),
		    osl_feature_set.logProbTakeBack(osl_info, move.move()));
	  ASSERT_EQ(PredictionModelLight::logProbSeePlus(info, sum, tweights),
		    osl_feature_set.logProbSeePlus(osl_info, move.move()));
	}
      }

      ApplyMoveOfTurn::doMove(state, moves[i]);
      progress.update(state, moves[i]);
      history.push(moves[i]);
      info.update(moves[i]);
      osl_info.reset(state, progress.progress16(), history,
		     info.threatmate_move);
    }
  }  
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
