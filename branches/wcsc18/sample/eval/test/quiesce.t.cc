/* quiesce.t.cc
 */
#include "quiesce.h"
#include "eval/eval.h"
#include "osl/record/csaString.h"
#include "osl/eval/pieceEval.h"
#include "osl/record/csaString.h"

#include <cppunit/TestCase.h>
#include <cppunit/extensions/HelperMacros.h>
#include <iostream>

class QuiesceTest : public CppUnit::TestFixture 
{
  CPPUNIT_TEST_SUITE(QuiesceTest);
  CPPUNIT_TEST(testConstruct);
  CPPUNIT_TEST(testCapture);
  CPPUNIT_TEST(testCheckmate);
  CPPUNIT_TEST(testPv);
  CPPUNIT_TEST_SUITE_END();
public:
  void testConstruct();
  void testCapture();
  void testCheckmate();
  void testPv();
};

CPPUNIT_TEST_SUITE_REGISTRATION(QuiesceTest);

using namespace osl;
using namespace osl::eval;
extern bool isShortTest;

const int Gold = gpsshogi::PieceEval().value(GOLD);
const int Bishop = gpsshogi::PieceEval().value(BISHOP);
const int Rook = gpsshogi::PieceEval().value(ROOK);

void QuiesceTest::testPv()
{
  NumEffectState state((CsaString(
			  "P1-KY-KE-GI-KI-OU-KI-GI-KE-KY\n"
			  "P2 * -HI *  *  *  *  * -KA *	\n"
			  "P3-FU-FU-FU-FU-FU * -FU-FU-FU\n"
			  "P4 *  *  *  *  * -FU *  *  *	\n"
			  "P5 *  *  *  *  *  *  *  *  *	\n"
			  "P6 *  * +FU *  *  *  *  *  *	\n"
			  "P7+FU+FU * +FU+FU+FU+FU+FU+FU\n"
			  "P8 * +KA *  *  *  *  * +HI *	\n"
			  "P9+KY+KE+GI+KI+OU+KI+GI+KE+KY\n"
			  "+\n").getInitialState()));
  
  MoveVector pv;
  int value;
  gpsshogi::PieceEval eval;
  gpsshogi::Quiesce quiesce(&eval, 1, 4);
  quiesce.quiesce(state, value, pv, -300, +300);
  CPPUNIT_ASSERT(pv.size() > 0);
}

void QuiesceTest::testConstruct()
{
  gpsshogi::PieceEval eval;
  {
    NumEffectState state((SimpleState(HIRATE)));
    gpsshogi::Quiesce quiesce(&eval);
    MoveVector pv;
    int value;
    quiesce.quiesce(state, value, pv);
    CPPUNIT_ASSERT_EQUAL(0, value);
    CPPUNIT_ASSERT(pv.empty());
  }
}

void QuiesceTest::testCapture()
{
  gpsshogi::PieceEval eval;
  gpsshogi::Quiesce quiesce(&eval);
  {
    NumEffectState state(CsaString(
			   "P1-KY-KE-GI * -OU-KI-GI-KE-KY\n"
			   "P2 * -HI *  *  *  *  * -KA * \n"
			   "P3-FU-FU-FU-FU-FU-FU-FU-FU-FU\n"
			   "P4 *  *  *  *  *  *  *  *  * \n"
			   "P5 *  *  *  *  *  *  * -KI * \n"
			   "P6 *  *  *  *  *  *  *  *  * \n"
			   "P7+FU+FU+FU+FU+FU+FU+FU * +FU\n"
			   "P8 * +KA *  *  *  *  * +HI * \n"
			   "P9+KY+KE+GI+KI+OU+KI+GI+KE+KY\n"
			   "P+00FU\n"
			   "+\n").getInitialState());
    MoveVector pv;
    int value;
    quiesce.quiesce(state, value, pv);
    CPPUNIT_ASSERT_EQUAL(Gold*2, value);
    const Move m25hi(Position(2,8),Position(2,5),ROOK,GOLD,false,BLACK);
    CPPUNIT_ASSERT_EQUAL((size_t)1, pv.size());
    CPPUNIT_ASSERT_EQUAL(m25hi, pv[0]);
  }
  {
    NumEffectState state(CsaString(
			   "P1-KY-KE-GI * -OU-KI-GI-KE-KY\n"
			   "P2 * -HI *  *  *  *  * -KA * \n"
			   "P3-FU-FU-FU-FU-FU-FU-FU-FU-FU\n"
			   "P4 *  *  *  *  *  *  * -KI * \n"
			   "P5 *  *  *  *  *  *  *  *  * \n"
			   "P6 *  *  *  *  *  *  *  *  * \n"
			   "P7+FU+FU+FU+FU+FU+FU+FU * +FU\n"
			   "P8 * +KA *  *  *  *  * +HI * \n"
			   "P9+KY+KE+GI+KI+OU+KI+GI+KE+KY\n"
			   "P+00FU\n"
			   "+\n").getInitialState());
    MoveVector pv;
    int value;
    quiesce.quiesce(state, value, pv);
    CPPUNIT_ASSERT_EQUAL(0, value);
    CPPUNIT_ASSERT_EQUAL((size_t)0, pv.size());
  }
  {
    NumEffectState state(CsaString(
			   "P1-KY-KE-GI * -OU-KI-GI-KE-KY\n"
			   "P2 *  *  *  *  *  *  * -KA * \n"
			   "P3-FU-FU-FU-FU-FU-FU-FU-FU-FU\n"
			   "P4 *  *  *  *  *  *  *  *  * \n"
			   "P5 *  *  *  *  *  *  *  *  * \n"
			   "P6 *  * -HI *  *  *  *  * -KI\n"
			   "P7+FU+FU+FU+FU+FU+FU+FU+FU+FU\n"
			   "P8 * +KA *  *  *  *  * +HI * \n"
			   "P9+KY+KE+GI+KI+OU+KI+GI+KE+KY\n"
			   "+\n").getInitialState());
    MoveVector pv;
    int value;
    quiesce.quiesce(state, value, pv);
    CPPUNIT_ASSERT_EQUAL(Rook*2, value);
    CPPUNIT_ASSERT_EQUAL((size_t)1, pv.size());
  }
  {
    NumEffectState state(CsaString(
			   "P1-KY-KE-GI * -OU-KI-GI-KE-KY\n"
			   "P2 * -HI *  *  *  *  * -KA * \n"
			   "P3-FU-FU-FU-FU-FU-FU-FU-FU-FU\n"
			   "P4+HI *  *  *  *  *  *  *  * \n"
			   "P5 *  *  *  *  *  *  *  *  * \n"
			   "P6 *  *  *  *  *  *  *  * -KI\n"
			   "P7+FU+FU+FU+FU+FU+FU+FU+FU+FU\n"
			   "P8 * +KA *  *  *  *  *  *  * \n"
			   "P9+KY+KE+GI+KI+OU+KI+GI+KE+KY\n"
			   "+\n").getInitialState());
    MoveVector pv;
    int value;
    quiesce.quiesce(state, value, pv);
    CPPUNIT_ASSERT_EQUAL(0, value);
    CPPUNIT_ASSERT_EQUAL((size_t)0, pv.size());
  }
  {
    NumEffectState state(CsaString(
			   "P1-KY-KE-GI-KI-OU-KI-GI-KE-KY\n"
			   "P2 *  *  *  *  *  *  * -KA * \n"
			   "P3-FU-FU-FU-FU-FU-FU-FU-FU-FU\n"
			   "P4+KI *  *  *  *  *  *  *  * \n"
			   "P5 *  *  *  *  *  *  *  *  * \n"
			   "P6 *  *  *  *  *  *  *  * -HI\n"
			   "P7+FU+FU+FU+FU+FU+FU+FU+FU+FU\n"
			   "P8 * +KA *  *  *  *  * +HI * \n"
			   "P9+KY+KE+GI+KI+OU * +GI+KE+KY\n"
			   "+\n").getInitialState());
    MoveVector pv;
    int value;
    quiesce.quiesce(state, value, pv);
    CPPUNIT_ASSERT_EQUAL(Rook*2 - Gold*2, value);
    CPPUNIT_ASSERT_EQUAL((size_t)2, pv.size());
  }
}

void QuiesceTest::testCheckmate()
{
  gpsshogi::PieceEval eval;
  gpsshogi::Quiesce quiesce(&eval);
  CPPUNIT_ASSERT(quiesce.infty(BLACK) > quiesce.infty(WHITE));
  CPPUNIT_ASSERT(quiesce.infty(BLACK) > Rook*4);
  {
    NumEffectState state(CsaString(
			   "P1 *  *  * -OU *  *  *  *  * \n"
			   "P2 *  *  *  *  *  *  *  *  * \n"
			   "P3 *  *  * +FU *  *  *  *  * \n"
			   "P4 *  *  * +KY *  *  *  *  * \n"
			   "P5 *  *  *  *  *  *  *  *  * \n"
			   "P6 *  *  *  *  *  *  *  *  * \n"
			   "P7 *  *  *  *  *  *  *  *  * \n"
			   "P8 *  *  *  *  *  *  *  *  * \n"
			   "P9 *  *  * +OU *  *  *  *  * \n"
			   "P-00AL\n"
			   "+\n").getInitialState());
    MoveVector pv;
    int value;
    quiesce.quiesce(state, value, pv);
    CPPUNIT_ASSERT_EQUAL(quiesce.infty(BLACK), value);
    const Move m62to(Position(6,3),Position(6,2),PPAWN,PTYPE_EMPTY,true,BLACK);
    CPPUNIT_ASSERT_EQUAL((size_t)1, pv.size());
    CPPUNIT_ASSERT_EQUAL(m62to, pv[0]);
  }
  {
    NumEffectState state(CsaString(
			   "P1 *  *  * -OU *  *  *  *  * \n"
			   "P2 *  *  *  *  *  *  *  *  * \n"
			   "P3 *  *  *  *  *  *  *  *  * \n"
			   "P4 *  *  *  *  *  *  *  *  * \n"
			   "P5 *  *  *  *  *  *  *  *  * \n"
			   "P6 *  *  * -KY *  *  *  *  * \n"
			   "P7 *  *  * -FU *  *  *  *  * \n"
			   "P8 *  *  *  *  *  *  *  *  * \n"
			   "P9 *  *  * +OU *  *  *  *  * \n"
			   "P+00AL\n"
			   "-\n").getInitialState());
    MoveVector pv;
    int value;
    quiesce.quiesce(state, value, pv);
    CPPUNIT_ASSERT_EQUAL(quiesce.infty(WHITE), value);
    const Move m68to(Position(6,7),Position(6,8),PPAWN,PTYPE_EMPTY,true,WHITE);
    CPPUNIT_ASSERT_EQUAL((size_t)1, pv.size());
    CPPUNIT_ASSERT_EQUAL(m68to, pv[0]);
  }
  {
    NumEffectState state(CsaString(
			   "P1-KY-KE-GI-KI-OU-KI-GI-KE-KY\n"
			   "P2 * -HI *  *  *  *  * -KA * \n"
			   "P3-FU-FU-FU-FU-FU-FU * -FU-FU\n"
			   "P4 *  *  *  *  *  * -FU *  * \n"
			   "P5 *  *  *  *  *  *  *  *  * \n"
			   "P6 *  * +FU *  *  *  *  *  * \n"
			   "P7+FU+FU * +FU+FU+FU+FU+FU+FU\n"
			   "P8 * +KA * +GI *  *  * +HI * \n"
			   "P9+KY+KE * +KI+OU+KI+GI+KE+KY\n"
			   "-\n").getInitialState());
    MoveVector pv;
    int value;
    quiesce.quiesce(state, value, pv);
    CPPUNIT_ASSERT(value < -Bishop*2);
    const Move m88um(Position(2,2),Position(8,8),PBISHOP,BISHOP,true,WHITE);
    CPPUNIT_ASSERT_EQUAL((size_t)1, pv.size());
    CPPUNIT_ASSERT_EQUAL(m88um, pv[0]);

    quiesce.clear();
    pv.clear();

    quiesce.quiesce(state, value, pv, -300, 300);
    CPPUNIT_ASSERT(value < -Bishop*2);
    CPPUNIT_ASSERT_EQUAL((size_t)1, pv.size());
    CPPUNIT_ASSERT_EQUAL(m88um, pv[0]);
  }
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
