/* eval.t.cc
 */
#include "eval.h"
#include "analyzer.h"
#include "osl/eval/pieceEval.h"
#include "osl/record/csaString.h"

#include <cppunit/TestCase.h>
#include <cppunit/extensions/HelperMacros.h>

class EvalTest : public CppUnit::TestFixture 
{
  CPPUNIT_TEST_SUITE(EvalTest);
  CPPUNIT_TEST(testConstruct);
  CPPUNIT_TEST(testAllDifferential);
  CPPUNIT_TEST_SUITE_END();
public:
  void testConstruct();
  void testAllDifferential();
};

CPPUNIT_TEST_SUITE_REGISTRATION(EvalTest);

using namespace osl;
using namespace osl::eval;
extern bool isShortTest;

const int Gold = gpsshogi::PieceEval().value(GOLD);
const int Rook = gpsshogi::PieceEval().value(ROOK);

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
  gpsshogi::PieceEval eval;
  {
    const NumEffectState state((SimpleState(HIRATE)));
    CPPUNIT_ASSERT_EQUAL(0, eval.eval(state));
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
    CPPUNIT_ASSERT_EQUAL(-Gold*2, eval.eval(state));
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
    CPPUNIT_ASSERT_EQUAL(Rook*2, eval.eval(state));
  }
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
