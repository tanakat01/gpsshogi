#include "eval/eval.h"
#include "eval/progress.h"
#include "eval/progressFeature.h"
#include "eval/openMidEnding.h"
#include "eval/openMid2Ending.h"
#include "analyzer.h"
#include "osl/eval/pieceEval.h"
#include "osl/record/csaString.h"
#include "osl/record/csaRecord.h"
#include "osl/apply_move/applyMove.h"
#include "osl/oslConfig.h"
#include "osl/eval/experimental/testEval.h"
#include "osl/progress/experimental/testProgress.h"
#include <ext/algorithm>
#include <fstream>
#include <iostream>

#include "gtest/gtest.h"

using namespace osl;
using namespace osl::eval;
extern bool isShortTest;

class EvalTest : public testing::Test
{
protected:
  void SetUp()
  {
    osl::eval::experimental::TestEval::setUp();
    osl::progress::experimental::TestProgress::setUp();
  }
  int Gold() { return gpsshogi::PieceEval().value(GOLD); }
  int Rook() { return gpsshogi::PieceEval().value(ROOK); }
  int total(const gpsshogi::Eval& eval, osl::vector<std::pair<int, double> >& diff) 
  {
    int sum = 0;
    for (size_t i=0; i<diff.size(); ++i) {
      sum += (int)(eval.flatValue(diff[i].first)*diff[i].second);
    }
    return sum;
  }
  void testConsistentBase(boost::ptr_vector<gpsshogi::Eval> &evals,
			  double error)
  {
    for (size_t j=0; j<evals.size(); ++j) {
      evals[j].setRandom();
    }
  
    std::ifstream ifs(OslConfig::testCsaFile("FILES"));
    ASSERT_TRUE(ifs);
    std::string file_name;
    for (int i=0;i<900 && (ifs >> file_name) ; i++)
    {
      if ((i % 100) == 0)
	std::cerr << '.';
      if (file_name == "") 
	break;
      file_name = OslConfig::testCsaFile(file_name);

      const Record record=CsaFile(file_name).getRecord();
      const vector<osl::Move> moves=record.getMoves();

      NumEffectState state(record.getInitialState());
    
      for (unsigned int i=0; i<moves.size(); i++) {
	const Move m = moves[i];
	ApplyMoveOfTurn::doMove(state, m);

	for (size_t j=0; j<evals.size(); ++j) {
	  const int value = evals[j].eval(state);
	
	  double features_value = -1;
	  vector<std::pair<int, double> > diffs;
	  evals[j].features(state, features_value, diffs, 0);
#ifndef L1BALL_NO_SORT
          ASSERT_TRUE(__gnu_cxx::is_sorted(diffs.begin(), diffs.end()));
#endif
	  if (value != total(evals[j], diffs)) {
	    std::cerr << "eval " << j << "\n" << state << m << " " << features_value << "\n";
	    for (size_t k=0; k<diffs.size(); ++k)
	      std::cerr << diffs[k].first << " " << diffs[k].second
			<< "  " << evals[j].flatValue(diffs[k].first) << "\n";
	    std::cerr << "inequality " << value << " " << total(evals[j], diffs) << "\n";
	  }
	  EXPECT_EQ(value, total(evals[j], diffs));
	  EXPECT_NEAR(value, features_value, error);
	}
      }
    }
  }
};

TEST_F(EvalTest, testStableTestEval)
{  
#ifdef EVAL_QUAD
  gpsshogi::StableOpenMid2Ending eval;
#else
  gpsshogi::StableOpenMidEnding eval;
#endif
  {
    std::string filename = OslConfig::home();
#ifdef EVAL_QUAD
    filename += "/data/test-eval-quad.txt";
#else
    filename += "/data/test-eval.txt";
#endif
    eval.load(filename.c_str());
  }
  using namespace osl;
  std::ifstream ifs(OslConfig::testCsaFile("FILES"));
  ASSERT_TRUE(ifs);
  std::string file_name;

  osl::eval::experimental::TestEval::setUp();
  osl::progress::experimental::TestProgress::setUp();
  for (int i=0;i<(isShortTest ? 10 : 200) && (ifs >> file_name) ; i++)
  {
    if (file_name == "")
      break;
    file_name = OslConfig::testCsaFile(file_name);
    const Record rec=CsaFile(file_name).getRecord();
    const vector<osl::Move> moves=rec.getMoves();
    NumEffectState state(rec.getInitialState());
    osl::eval::experimental::TestEval test_eval(state);
    for (unsigned int i=0; i<moves.size(); i++){
      const Move m = moves[i];
      ApplyMoveOfTurn::doMove(state, m);
      test_eval.update(state, m);
      // test_eval.debug();
      ASSERT_EQ(test_eval.openingValue(), eval.openingValue(state)) << state << m;
      ASSERT_EQ(test_eval.midgameValue(), eval.midgameValue(state)) << state << m;
#ifdef EVAL_QUAD
      ASSERT_EQ(test_eval.midgame2Value(), eval.midgame2Value(state)) << state << m;
#endif
      ASSERT_EQ(test_eval.endgameValue(), eval.endgameValue(state)) << state << m;
      ASSERT_EQ(test_eval.progressIndependentValue(), eval.progressIndependentValue(state)) << state << m;
      ASSERT_NEAR(test_eval.value(), eval.eval(state), 2.0) << state << m;
    }
  } 
}
TEST_F(EvalTest, testAllDifferential)
{
  gpsshogi::PieceEval eval;
  double value;
  {
    const NumEffectState state(CsaString(
				 "P1-KY-KE-GI-KI-OU-KI-GI-KE-KY\n"
				 "P2 * -HI *  *  *  *  * -KA * \n"
				 "P3-FU-FU-FU-FU-FU-FU-FU-FU-FU\n"
				 "P4 *  *  *  *  *  *  *  *  * \n"
				 "P5 *  *  * -KI *  *  *  *  * \n"
				 "P6 *  *  *  *  *  *  *  *  * \n"
				 "P7+FU+FU+FU+FU+FU+FU+FU+FU+FU\n"
				 "P8 * +KA *  *  *  *  * +HI * \n"
				 "P9+KY+KE+GI * +OU+KI+GI+KE+KY\n"
				 "+\n").getInitialState());
    gpsshogi::MoveData md;
    eval.features(state, value, md.diffs, 0);
  }
  {
    const NumEffectState state(CsaString(
				 "P1-KY-KE-GI-KI-OU-KI-GI-KE-KY\n"
				 "P2 * -HI *  *  *  *  * -KA * \n"
				 "P3-FU-FU-FU-FU-FU * -FU-FU-FU\n"
				 "P4 *  *  *  *  * +KA *  *  * \n"
				 "P5 *  *  *  *  *  *  *  *  * \n"
				 "P6 *  * +FU *  *  *  *  *  * \n"
				 "P7+FU+FU * +FU+FU+FU+FU+FU+FU\n"
				 "P8 *  *  *  *  *  *  * +HI * \n"
				 "P9+KY+KE+GI+KI+OU+KI+GI+KE+KY\n"
				 "P+00FU\n"
				 "-\n").getInitialState());
    gpsshogi::MoveData md;
    eval.features(state, value, md.diffs, 0);
  }
}

TEST_F(EvalTest, testConstruct)
{
  ASSERT_TRUE(osl::eval::experimental::TestEval::setUp());
  ASSERT_TRUE(osl::progress::experimental::TestProgress::setUp());
  gpsshogi::PieceEval eval;
  gpsshogi::RichEval reval(0);
  {
    const NumEffectState state((SimpleState(HIRATE)));
    EXPECT_EQ(0, eval.eval(state));
    EXPECT_EQ(0, reval.eval(state));
  }
  
  {
    const NumEffectState state(CsaString(
			      "P1-KY-KE-GI-KI-OU-KI-GI-KE-KY\n"
			      "P2 * -HI *  *  *  *  * -KA * \n"
			      "P3-FU-FU-FU-FU-FU-FU-FU-FU-FU\n"
			      "P4 *  *  *  *  *  *  *  *  * \n"
			      "P5 *  *  * -KI *  *  *  *  * \n"
			      "P6 *  *  *  *  *  *  *  *  * \n"
			      "P7+FU+FU+FU+FU+FU+FU+FU+FU+FU\n"
			      "P8 * +KA *  *  *  *  * +HI * \n"
			      "P9+KY+KE+GI * +OU+KI+GI+KE+KY\n"
			      "+\n").getInitialState());
    EXPECT_EQ(-Gold()*2, eval.eval(state));
    EXPECT_EQ(-Gold()*2, reval.eval(state));

    double value = -1;
    vector<std::pair<int, double> > diffs;
    reval.features(state, value, diffs, 0);
    EXPECT_EQ(-Gold()*2, static_cast<int>(value));
  }

  {
    const NumEffectState state(CsaString(
			      "P1-KY-KE-GI-KI-OU-KI-GI-KE-KY\n"
			      "P2 *  *  *  *  *  *  * -KA * \n"
			      "P3-FU-FU-FU-FU-FU-FU-FU-FU-FU\n"
			      "P4 *  *  *  *  *  *  *  *  * \n"
			      "P5 *  *  *  *  *  *  *  *  * \n"
			      "P6 *  *  *  *  *  *  *  *  * \n"
			      "P7+FU+FU+FU+FU+FU+FU+FU+FU+FU\n"
			      "P8 * +KA *  *  *  *  * +HI * \n"
			      "P9+KY+KE+GI+KI+OU+KI+GI+KE+KY\n"
			      "P+00HI\n"
			      "+\n").getInitialState());
    EXPECT_EQ(Rook()*2, eval.eval(state));
    EXPECT_EQ(Rook()*2, reval.eval(state));
  }
}

TEST_F(EvalTest, testConsistent)
{
  boost::ptr_vector<gpsshogi::Eval> evals;
  evals.push_back(new gpsshogi::PieceEval);
  evals.push_back(new gpsshogi::RichEval(0));
  evals.push_back(new gpsshogi::RichEval(1));
  evals.push_back(new gpsshogi::RichEval(2));
  evals.push_back(new gpsshogi::ProgressEval());
  testConsistentBase(evals, 0.1);
}

TEST_F(EvalTest, testConsistentProgress)
{
  boost::ptr_vector<gpsshogi::Eval> evals;
  evals.push_back(new gpsshogi::ProgressRichEval(0));
  evals.push_back(new gpsshogi::ProgressRichEval(1));
  evals.push_back(new gpsshogi::ProgressRichEval(2));
  evals.push_back(new gpsshogi::ProgressKingTable());
#ifdef LEARN_TEST_PROGRESS
  evals.push_back(new gpsshogi::HandProgressFeatureEval());
  evals.push_back(new gpsshogi::EffectProgressFeatureEval());
#endif
  evals.push_back(new gpsshogi::YProgressProgress());
  evals.push_back(new gpsshogi::OpenMidEndingForTest(1));
  evals.push_back(new gpsshogi::KOpenMidEnding());
  evals.push_back(new gpsshogi::KOpenMid2Ending());
  testConsistentBase(evals, 0.1 * 16);
}

TEST_F(EvalTest, testConsistentUpdate)
{
  boost::ptr_vector<gpsshogi::Eval> evals;
  evals.push_back(new gpsshogi::PieceEval);
  evals.push_back(new gpsshogi::RichEval(0));
  evals.push_back(new gpsshogi::RichEval(1));
  evals.push_back(new gpsshogi::RichEval(2));
  evals.push_back(new gpsshogi::ProgressRichEval(0));
  evals.push_back(new gpsshogi::ProgressRichEval(1));
  evals.push_back(new gpsshogi::ProgressRichEval(2));
  evals.push_back(new gpsshogi::ProgressKingTable());
#ifdef LEARN_TEST_PROGRESS
  evals.push_back(new gpsshogi::HandProgressFeatureEval());
  evals.push_back(new gpsshogi::EffectProgressFeatureEval());
#endif
  evals.push_back(new gpsshogi::YProgressProgress());
  evals.push_back(new gpsshogi::OpenMidEndingForTest(1));
  evals.push_back(new gpsshogi::KOpenMidEnding());
  evals.push_back(new gpsshogi::KOpenMid2Ending());
//  evals.push_back(new gpsshogi::ProgressEval());

  osl::vector<int> values(evals.size());
  for (size_t j=0; j<evals.size(); ++j) {
    evals[j].setRandom();
  }
  
  std::ifstream ifs(OslConfig::testCsaFile("FILES"));
  ASSERT_TRUE(ifs);
  std::string file_name;
  for (int i=0;i<900 && (ifs >> file_name) ; i++)
  {
    if ((i % 100) == 0)
      std::cerr << '.';
    if (file_name == "") 
      break;
    file_name = OslConfig::testCsaFile(file_name);

    const Record record=CsaFile(file_name).getRecord();
    const vector<osl::Move> moves=record.getMoves();

    NumEffectState state(record.getInitialState());
    
    boost::ptr_vector<gpsshogi::EvalValueStack> eval_values;
    for (size_t j=0; j<evals.size(); ++j) {
      values[j] = evals[j].eval(state);
      eval_values.push_back(evals[j].newStack(state));
    }
    for (unsigned int i=0; i<moves.size(); i++) {
      const Move m = moves[i];
      ApplyMoveOfTurn::doMove(state, m);

      for (size_t j=0; j<evals.size(); ++j) {
	const int value = evals[j].eval(state);

	eval_values[j].push(state, m);
	EXPECT_EQ(value, eval_values[j].value())
	  << "eval " << j << "\n" << state << m << "\n";
      }
      if (! state.inCheck()) {
	state.changeTurn();
	for (size_t j=0; j<evals.size(); ++j) {
	  eval_values[j].push(state, Move::PASS(alt(state.getTurn())));
	  const int value = evals[j].eval(state);
	  EXPECT_EQ(value, eval_values[j].value())
	    << " eval(pass) " << j << "\n" << state << m << "\n";
	  eval_values[j].pop();
	}
	state.changeTurn();
      }
    }
  }
}

TEST_F(EvalTest, testSymmetry)
{  
  boost::ptr_vector<gpsshogi::Eval> evals;
  evals.push_back(new gpsshogi::PieceEval);
  evals.push_back(new gpsshogi::RichEval(0));
  evals.push_back(new gpsshogi::RichEval(1));
  evals.push_back(new gpsshogi::RichEval(2));
  evals.push_back(new gpsshogi::ProgressRichEval(0));
  evals.push_back(new gpsshogi::ProgressRichEval(1));
  evals.push_back(new gpsshogi::ProgressRichEval(2));
  evals.push_back(new gpsshogi::ProgressKingTable());
#ifdef LEARN_TEST_PROGRESS
  evals.push_back(new gpsshogi::HandProgressFeatureEval());
  evals.push_back(new gpsshogi::EffectProgressFeatureEval());
#endif
  evals.push_back(new gpsshogi::YProgressProgress());
  evals.push_back(new gpsshogi::OpenMidEndingForTest(1));
  evals.push_back(new gpsshogi::KOpenMidEnding());
  evals.push_back(new gpsshogi::KOpenMid2Ending());
  // evals.push_back(new gpsshogi::ProgressEval());
  for (size_t j=0; j<evals.size(); ++j) {
    evals[j].setRandom();
  }

  using namespace osl;
  std::ifstream ifs(OslConfig::testCsaFile("FILES"));
  ASSERT_TRUE(ifs);
  std::string file_name;
  for (int i=0;i<(isShortTest ? 10 : 200) && (ifs >> file_name) ; i++)
  {
    if (file_name == "")
      break;
    file_name = OslConfig::testCsaFile(file_name);
    const Record rec=CsaFile(file_name).getRecord();
    const vector<osl::Move> moves=rec.getMoves();
    NumEffectState state(rec.getInitialState());
    for (unsigned int i=0; i<moves.size(); i++){
      const Move m = moves[i];
      ApplyMoveOfTurn::doMove(state, m);
      NumEffectState state_r(state.rotate180());
      for (size_t j=0; j<evals.size(); ++j) {
	if (evals[j].eval(state) != -evals[j].eval(state_r)) {
	  std::cerr << "asymmetry found\n" << state
		    << m
		    << "\n";
	  evals[j].showEvalSummary(state);
	  std::cerr << "\n";
	  evals[j].showEvalSummary(state_r);
	}
	EXPECT_EQ(evals[j].eval(state), -evals[j].eval(state_r));  
      }
    }
  } 
}

#ifdef LEARN_TEST_PROGRESS
TEST_F(EvalTest, testStableProgress)
{  
  gpsshogi::StableEffectProgressFeatureEval progress;
  {
    std::string filename = OslConfig::home();
    filename += "/data/test-progress.txt";
    progress.load(filename.c_str());
  }
  using namespace osl;
  std::ifstream ifs(OslConfig::testCsaFile("FILES"));
  ASSERT_TRUE(ifs);
  std::string file_name;

  osl::progress::experimental::TestProgress::setUp();
  ASSERT_EQ(osl::progress::experimental::TestProgress::maxProgress(),
	    progress.maxProgress() / 4) << progress.maxProgress();
  for (int i=0;i<(isShortTest ? 10 : 200) && (ifs >> file_name) ; i++)
  {
    if (file_name == "")
      break;
    file_name = OslConfig::testCsaFile(file_name);
    const Record rec=CsaFile(file_name).getRecord();
    const vector<osl::Move> moves=rec.getMoves();
    NumEffectState state(rec.getInitialState());
    osl::progress::experimental::TestProgress test_progress(state);
    for (unsigned int i=0; i<moves.size(); i++){
      const Move m = moves[i];
      ApplyMoveOfTurn::doMove(state, m);
      test_progress.update(state, m);
      EXPECT_EQ(test_progress.progress(),
		std::max(std::min(progress.progress(state),
				  progress.maxProgress() - 4), 0) / 4)
	<< state << m;
    }
  } 
}
#endif

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
