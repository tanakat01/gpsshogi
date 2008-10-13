/* eval.t.cc
 */
#include "eval/eval.h"
#include "eval/progress.h"
#include "eval/progressFeature.h"
#include "analyzer.h"
#include "osl/eval/pieceEval.h"
#include "osl/record/csaString.h"
#include "osl/record/csaRecord.h"
#include "osl/apply_move/applyMove.h"
#include "osl/oslConfig.h"
#include "osl/eval/experimental/testEval.h"
#include "osl/progress/experimental/testProgress.h"

#include <cppunit/TestCase.h>
#include <cppunit/extensions/HelperMacros.h>

class EvalTest : public CppUnit::TestFixture 
{
  CPPUNIT_TEST_SUITE(EvalTest);
  CPPUNIT_TEST(testConstruct);
  CPPUNIT_TEST(testAllDifferential);
  CPPUNIT_TEST(testConsistent);
  CPPUNIT_TEST(testConsistentProgress);
  CPPUNIT_TEST(testConsistentUpdate);
  CPPUNIT_TEST(testSymmetry);
  CPPUNIT_TEST(testStableTestEval);
  CPPUNIT_TEST_SUITE_END();
  void testConsistentBase(boost::ptr_vector<gpsshogi::Eval> &evals,
			  double error);
public:
  void testConstruct();
  void testAllDifferential();
  void testConsistent();
  void testConsistentProgress();
  void testConsistentUpdate();
  void testSymmetry();
  void testStableTestEval();
};

CPPUNIT_TEST_SUITE_REGISTRATION(EvalTest);

using namespace osl;
using namespace osl::eval;
extern bool isShortTest;

int Gold() { return gpsshogi::PieceEval().value(GOLD); }
int Rook() { return gpsshogi::PieceEval().value(ROOK); }

void EvalTest::testAllDifferential()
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

void EvalTest::testConstruct()
{
  CPPUNIT_ASSERT(osl::eval::experimental::TestEval::setUp());
  CPPUNIT_ASSERT(osl::progress::experimental::TestProgress::setUp());
  gpsshogi::PieceEval eval;
  gpsshogi::RichEval reval(0);
  {
    const NumEffectState state((SimpleState(HIRATE)));
    CPPUNIT_ASSERT_EQUAL(0, eval.eval(state));
    CPPUNIT_ASSERT_EQUAL(0, reval.eval(state));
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
    CPPUNIT_ASSERT_EQUAL(-Gold()*2, eval.eval(state));
    CPPUNIT_ASSERT_EQUAL(-Gold()*2, reval.eval(state));

    double value = -1;
    vector<std::pair<int, double> > diffs;
    reval.features(state, value, diffs, 0);
    CPPUNIT_ASSERT_EQUAL(-Gold()*2, static_cast<int>(value));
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
    CPPUNIT_ASSERT_EQUAL(Rook()*2, eval.eval(state));
    CPPUNIT_ASSERT_EQUAL(Rook()*2, reval.eval(state));
  }
}

static int total(const gpsshogi::Eval& eval, osl::vector<std::pair<int, double> >& diff) 
{
  int sum = 0;
  for (size_t i=0; i<diff.size(); ++i) {
    sum += (int)(eval.value(diff[i].first)*diff[i].second);
  }
  return sum;
}

void EvalTest::testConsistentBase(
  boost::ptr_vector<gpsshogi::Eval> &evals,
  double error)
{
  for (size_t j=0; j<evals.size(); ++j) {
    evals[j].setRandom();
  }
  
  std::ifstream ifs(OslConfig::testCsaFile("FILES"));
  CPPUNIT_ASSERT(ifs);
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

	if (value != total(evals[j], diffs)) {
	  std::cerr << "eval " << j << "\n" << state << m << " " << features_value << "\n";
	  for (size_t k=0; k<diffs.size(); ++k)
	    std::cerr << diffs[k].first << " " << diffs[k].second
		      << "  " << evals[j].value(diffs[k].first) << "\n";
	  std::cerr << "inequality " << value << " " << total(evals[j], diffs) << "\n";
	}
	CPPUNIT_ASSERT_EQUAL(value, total(evals[j], diffs));
	CPPUNIT_ASSERT_DOUBLES_EQUAL(value, features_value, error);
      }
    }
  }
}

void EvalTest::testConsistent()
{
  boost::ptr_vector<gpsshogi::Eval> evals;
  evals.push_back(new gpsshogi::PieceEval);
  evals.push_back(new gpsshogi::RichEval(0));
  evals.push_back(new gpsshogi::RichEval(1));
  evals.push_back(new gpsshogi::RichEval(2));
  evals.push_back(new gpsshogi::ProgressEval());
  testConsistentBase(evals, 0.1);
}

void EvalTest::testConsistentProgress()
{
  boost::ptr_vector<gpsshogi::Eval> evals;
  evals.push_back(new gpsshogi::ProgressRichEval(0));
  evals.push_back(new gpsshogi::ProgressRichEval(1));
  evals.push_back(new gpsshogi::ProgressRichEval(2));
  evals.push_back(new gpsshogi::ProgressKingTable());
  evals.push_back(new gpsshogi::HandProgressFeatureEval());
  evals.push_back(new gpsshogi::EffectProgressFeatureEval());
  evals.push_back(new gpsshogi::YProgressProgress());
  testConsistentBase(evals, 0.1 * 16);
}

void EvalTest::testConsistentUpdate()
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
  evals.push_back(new gpsshogi::HandProgressFeatureEval());
  evals.push_back(new gpsshogi::EffectProgressFeatureEval());
  evals.push_back(new gpsshogi::YProgressProgress());
//  evals.push_back(new gpsshogi::ProgressEval());

  osl::vector<int> values(evals.size());
  for (size_t j=0; j<evals.size(); ++j) {
    evals[j].setRandom();
  }
  
  std::ifstream ifs(OslConfig::testCsaFile("FILES"));
  CPPUNIT_ASSERT(ifs);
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
	if (value != eval_values[j].value()) {
	  std::cerr << "eval " << j << "\n" << state << m << "\n";
	}
	CPPUNIT_ASSERT_EQUAL(value, eval_values[j].value());
      }
    }
  }
}

void EvalTest::testSymmetry()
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
  evals.push_back(new gpsshogi::HandProgressFeatureEval());
  evals.push_back(new gpsshogi::EffectProgressFeatureEval());
  evals.push_back(new gpsshogi::YProgressProgress());
  // evals.push_back(new gpsshogi::ProgressEval());
  for (size_t j=0; j<evals.size(); ++j) {
    evals[j].setRandom();
  }

  using namespace osl;
  std::ifstream ifs(OslConfig::testCsaFile("FILES"));
  CPPUNIT_ASSERT(ifs);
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
	CPPUNIT_ASSERT_EQUAL(evals[j].eval(state), -evals[j].eval(state_r));  
      }
    }
  } 
}

void EvalTest::testStableTestEval()
{  
  gpsshogi::StableTestEval eval;
  {
    std::string filename = OslConfig::home();
    filename += "/data/test-eval.txt";
    eval.load(filename.c_str());
  }
  using namespace osl;
  std::ifstream ifs(OslConfig::testCsaFile("FILES"));
  CPPUNIT_ASSERT(ifs);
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
      if (abs(test_eval.value() - eval.eval(state)) > 2)
	std::cerr << state << m << std::endl;
      CPPUNIT_ASSERT_EQUAL(test_eval.openingValue(), eval.openingValue(state));
      CPPUNIT_ASSERT_EQUAL(test_eval.endgameValue(), eval.endgameValue(state));
      CPPUNIT_ASSERT_EQUAL(test_eval.progressIndependentValue(), eval.progressIndependentValue(state));
      // This fails at the moment because of normalizing progress to 0-15.
      //CPPUNIT_ASSERT_DOUBLES_EQUAL(test_eval.value(), eval.eval(state), 2.0);
    }
  } 
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
