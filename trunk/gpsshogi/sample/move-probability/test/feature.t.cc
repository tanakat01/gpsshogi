#include "feature.h"
#include "osl/record/csaString.h"
#include "osl/record/csa.h"
#include "osl/oslConfig.h"
#include "gtest/gtest.h"

using namespace osl;
struct FeatureTest : public testing::Test
{
  void SetUp()
  {
    OslConfig::setUp();
  }
};

using gpsshogi::StateInfo;
TEST_F(FeatureTest, patternCommon)
{
  ASSERT_EQ(48, gpsshogi::PatternCommon::PromotionBase);
  ASSERT_EQ(64, gpsshogi::PatternCommon::SquareDim);
}

TEST_F(FeatureTest, supportAttack)
{  
  vector<Move> moves;
  {
    NumEffectState state(CsaString(
			   "P1-OU-KE-GI *  *  *  * -KE-KY\n"
			   "P2-KY * -KI * -KI *  *  *  * \n"
			   "P3-FU-FU-FU-FU-FU-GI-HI-FU-FU\n"
			   "P4 *  *  *  *  *  *  *  *  * \n"
			   "P5 *  *  *  *  * -FU+GI+FU * \n"
			   "P6+FU * +FU * +FU *  *  *  * \n"
			   "P7 * +FU * +FU * +FU *  * +FU\n"
			   "P8 *  * +OU+GI+KI *  * +HI * \n"
			   "P9+KY+KE * +KI *  *  * +KE+KY\n"
			   "P+00KA00FU\n"
			   "P-00KA00FU\n"
			   "+\n").getInitialState());
    Move m36fu(Square(3,6),PAWN,BLACK);
    size_t index = gpsshogi::ToEffect::supportAttack
      (StateInfo(state,moves,-1), Square(3,5), m36fu);
    ASSERT_EQ(PTYPE_EMPTY*PTYPE_SIZE + ROOK, index);
  }
}

TEST_F(FeatureTest, blockLong)
{
  using gpsshogi::BlockLong;
  ASSERT_EQ(0, BlockLong::longAttackIndex(newPtypeO(BLACK, LANCE)));
  ASSERT_EQ(1, BlockLong::longAttackIndex(newPtypeO(BLACK, BISHOP)));
  ASSERT_EQ(2, BlockLong::longAttackIndex(newPtypeO(BLACK, ROOK)));
  ASSERT_EQ(3, BlockLong::longAttackIndex(newPtypeO(BLACK, PROOK)));
  ASSERT_EQ(3, BlockLong::longAttackIndex(newPtypeO(BLACK, PBISHOP)));
  ASSERT_EQ(4, BlockLong::longAttackIndex(newPtypeO(WHITE, LANCE)));
  ASSERT_EQ(5, BlockLong::longAttackIndex(newPtypeO(WHITE, BISHOP)));
  ASSERT_EQ(6, BlockLong::longAttackIndex(newPtypeO(WHITE, ROOK)));
  ASSERT_EQ(7, BlockLong::longAttackIndex(newPtypeO(WHITE, PROOK)));
  ASSERT_EQ(7, BlockLong::longAttackIndex(newPtypeO(WHITE, PBISHOP)));
  vector<Move> moves;
  {
    NumEffectState state(CsaString(
			   "P1-OU-KE-GI *  *  *  * -KE-KY\n"
			   "P2-KY * -KI * -KI *  *  *  * \n"
			   "P3-FU-FU-FU-FU-FU-GI-HI-FU-FU\n"
			   "P4 *  *  * -KA *  *  *  *  * \n"
			   "P5 *  *  *  *  * -FU+GI+FU * \n"
			   "P6+FU * +FU * +FU * +FU *  * \n"
			   "P7 * +FU * +FU * +FU *  * +FU\n"
			   "P8 *  * +OU+GI+KI *  * +HI * \n"
			   "P9+KY+KE * +KI *  *  * +KE+KY\n"
			   "P+00KA\n"
			   "P-00FU\n"
			   "+\n").getInitialState());
    gpsshogi::index_list_t index;
    Move m55(Square(5,5), BISHOP, BLACK);
    BlockLong::findAll(StateInfo(state,moves,-1), m55, index);
    const int base = BlockLong::ptypeSupport(BISHOP, true);
    int add = (BlockLong::longAttackIndex(newPtypeO(WHITE,BISHOP))*PTYPEO_SIZE
		+ ptypeOIndex(newPtypeO(BLACK,ROOK)))*8;
    ASSERT_EQ(6, index.size());
    ASSERT_EQ(base+add, index[0].first);
    ASSERT_EQ(base+add+2, index[1].first);
    ASSERT_EQ(base+add+3, index[2].first);
    ASSERT_EQ(base+add+4, index[3].first);
    ASSERT_EQ(base+add+5, index[4].first);
    ASSERT_EQ(base+add+6, index[5].first);
  } 
  {
    NumEffectState state(CsaString(
			   "P1-OU-KE-GI *  *  *  * -KE-KY\n"
			   "P2-KY * -KI * -KI *  *  *  * \n"
			   "P3-FU-FU-FU-FU-FU-GI-HI-FU-FU\n"
			   "P4 *  *  * -KA *  *  *  *  * \n"
			   "P5 *  *  *  *  * -FU+GI+FU * \n"
			   "P6+FU * +FU * +FU * +FU *  * \n"
			   "P7 * +FU * +FU * +FU *  * +FU\n"
			   "P8 *  * +OU+GI+KI *  * +HI * \n"
			   "P9+KY+KE * +KI *  *  * +KY+KE\n" // KY
			   "P+00KA\n"
			   "P-00FU\n"
			   "+\n").getInitialState());
    gpsshogi::index_list_t index;
    Move m55(Square(5,5), BISHOP, BLACK);
    BlockLong::findAll(StateInfo(state,moves,-1), m55, index);
    const int base = BlockLong::ptypeSupport(BISHOP, true);
    int add = (BlockLong::longAttackIndex(newPtypeO(WHITE,BISHOP))*PTYPEO_SIZE
		+ ptypeOIndex(newPtypeO(BLACK,ROOK)))*8;
    ASSERT_EQ(5, index.size());
    ASSERT_EQ(base+add, index[0].first);
    ASSERT_EQ(base+add+3, index[1].first);
    ASSERT_EQ(base+add+4, index[2].first);
    ASSERT_EQ(base+add+5, index[3].first);
    ASSERT_EQ(base+add+6, index[4].first);
  } 
  {
    NumEffectState state(CsaString(
			   "P1-OU-KE-GI *  *  *  * -KE-KY\n"
			   "P2-KY * -KI * -KI *  *  *  * \n"
			   "P3-FU-FU-FU-FU-FU-GI-HI-FU-FU\n"
			   "P4 *  *  * -KA *  *  *  *  * \n"
			   "P5 *  *  *  *  * -FU+GI+FU * \n"
			   "P6+FU * +FU * +FU * +FU *  * \n"
			   "P7 * +FU * +FU * +FU *  * +FU\n"
			   "P8 *  * +OU+GI+KI *  * -HI * \n"
			   "P9+KY+KE * +KI *  *  * +KE+KY\n"
			   "P+00KA\n"
			   "P-00FU\n"
			   "+\n").getInitialState());
    gpsshogi::index_list_t index;
    Move m55(Square(5,5), BISHOP, BLACK);
    BlockLong::findAll(StateInfo(state,moves,-1), m55, index);
    const int base = BlockLong::ptypeSupport(BISHOP, true);
    int add = (BlockLong::longAttackIndex(newPtypeO(WHITE,BISHOP))*PTYPEO_SIZE
		+ ptypeOIndex(newPtypeO(WHITE,ROOK)))*8;
    ASSERT_EQ(6, index.size());
    ASSERT_EQ(base+add, index[0].first);
    ASSERT_EQ(base+add+2, index[1].first);
    ASSERT_EQ(base+add+3, index[2].first);
    ASSERT_EQ(base+add+4, index[3].first);
    ASSERT_EQ(base+add+5, index[4].first);
    ASSERT_EQ(base+add+6, index[5].first);
  } 
  {
    NumEffectState state(CsaString(
			   "P1-OU-KE-GI *  *  *  * -KE-KY\n"
			   "P2-KY * -KI * -KI *  *  *  * \n"
			   "P3-FU-FU-FU-FU-FU-GI-HI-FU-FU\n"
			   "P4 *  *  * -KA *  *  *  *  * \n"
			   "P5 *  *  *  *  * -FU+GI+FU * \n"
			   "P6+FU * +FU * +FU * +FU *  * \n"
			   "P7 * +FU * +FU * +FU *  * +FU\n"
			   "P8 *  * +OU+GI+KI *  * +HI * \n"
			   "P9+KY+KE * +KI *  *  * +KE+KY\n"
			   "P+00FU\n"
			   "P-00KA\n"
			   "-\n").getInitialState());
    gpsshogi::index_list_t index;
    Move m55(Square(5,5), BISHOP, WHITE);
    BlockLong::findAll(StateInfo(state,moves,-1), m55, index);
    const int base = BlockLong::ptypeSupport(BISHOP, true);
    int add = (BlockLong::longAttackIndex(newPtypeO(BLACK,BISHOP))*PTYPEO_SIZE // turn's
	       + ptypeOIndex(newPtypeO(WHITE,ROOK)))*8;     // opponent's
    ASSERT_EQ(1, index.size());
    ASSERT_EQ(base+add, index[0].first);
  } 
  {
    NumEffectState state(CsaString(
			   "P1-OU-KE-GI *  *  *  * -KE-KY\n"
			   "P2-KY * -KI * -KI *  *  *  * \n"
			   "P3-FU-FU-FU-FU-FU-GI-HI-FU-FU\n"
			   "P4 *  *  * +KA *  *  *  *  * \n"
			   "P5 *  *  *  *  * -FU+GI+FU * \n"
			   "P6+FU * +FU * +FU * +FU *  * \n"
			   "P7 * +FU * +FU * +FU *  * +FU\n"
			   "P8 *  * +OU+GI+KI *  * -HI * \n"
			   "P9+KY+KE * +KI *  *  * +KE+KY\n"
			   "P+00FU\n"
			   "P-00KA\n"
			   "-\n").getInitialState());
    gpsshogi::index_list_t index;
    Move m55(Square(5,5), BISHOP, WHITE);
    BlockLong::findAll(StateInfo(state,moves,-1), m55, index);
    const int base = BlockLong::ptypeSupport(BISHOP, false);
    int add = (BlockLong::longAttackIndex(newPtypeO(WHITE,BISHOP))*PTYPEO_SIZE // opponent's
	       + ptypeOIndex(newPtypeO(BLACK,ROOK)))*8;     // turn's
    ASSERT_EQ(2, index.size());
    ASSERT_EQ(base+add, index[0].first);
  } 
  {
    NumEffectState state(CsaString(
			   "P1-OU-KE-GI *  *  *  * -KE-KY\n"
			   "P2-KY * -KI * -KI *  *  *  * \n"
			   "P3-FU-FU-FU-FU-FU-GI-HI-FU-FU\n"
			   "P4 *  *  * -KA *  *  *  *  * \n"
			   "P5 *  *  *  *  * -FU+GI+FU * \n"
			   "P6+FU * +FU * +FU * +FU *  * \n"
			   "P7 * +FU * +FU * +FU *  * +FU\n"
			   "P8 *  * +OU+GI+KI * +HI *  * \n"
			   "P9+KY+KE * +KI *  * +KE+KY * \n" // edge
			   "P+00KA\n"
			   "P-00FU\n"
			   "+\n").getInitialState());
    gpsshogi::index_list_t index;
    Move m55(Square(5,5), BISHOP, BLACK);
    BlockLong::findAll(StateInfo(state,moves,-1), m55, index);
    const int base = BlockLong::ptypeSupport(BISHOP, true);
    int add = (BlockLong::longAttackIndex(newPtypeO(WHITE,BISHOP))*PTYPEO_SIZE
	       + ptypeOIndex(PTYPEO_EMPTY))*8;
    ASSERT_EQ(3, index.size());
    ASSERT_EQ(base+add, index[0].first);
    ASSERT_EQ(base+add+2, index[1].first);
    ASSERT_EQ(base+add+3, index[2].first);
  } 
}

TEST_F(FeatureTest, lureGold)
{  
  vector<Move> moves;
  {
    NumEffectState state(CsaString(
			   "P1 * -OU *  * -GI * +RY  *  * \n"
			   "P2 *  *  *  * -KI *  *  *  * \n"
			   "P3 *  *  * +FU *  *  *  *  * \n"
			   "P4 *  *  *  *  *  * -GI *  * \n"
			   "P5 *  *  *  *  *  *  *  *  * \n"
			   "P6 *  *  *  *  *  *  *  *  * \n"
			   "P7 *  *  *  *  *  *  *  *  * \n"
			   "P8 *  *  * +KI *  * +KI *  * \n"
			   "P9 * +OU * +GI *  * +FU-TO * \n"
			   "P-00AL\n"
			   "+\n").getInitialState());
    StateInfo info(state,moves,-1);
    ASSERT_EQ(6, info.pinned_gold.size());
    ASSERT_EQ(Square(5,3), info.pinned_gold[0].first);
    ASSERT_EQ(state.pieceOnBoard(Square(5,1)),
	      info.pinned_gold[0].second);

    ASSERT_EQ(Square(4,7), info.pinned_gold[1].first);
    ASSERT_EQ(Square(3,7), info.pinned_gold[2].first);
    ASSERT_EQ(Square(2,7), info.pinned_gold[3].first);
    ASSERT_EQ(state.pieceOnBoard(Square(3,9)),
	      info.pinned_gold[1].second);
  }
  {
    NumEffectState state(CsaString(
			   "P1-KY *  *  * -HI-KI * -KE * \n"
			   "P2-KY *  * +GI *  * -KI * -OU\n"
			   "P3 *  *  * +UM * +FU * -FU-FU\n"
			   "P4 *  *  * -FU * -FU *  *  * \n"
			   "P5 * -FU *  *  *  * +FU *  * \n"
			   "P6-FU * +FU+FU *  * +GI+FU * \n"
			   "P7 * +FU+GI * +FU *  *  *  * \n"
			   "P8+FU+OU+KI+KI *  *  *  *  * \n"
			   "P9+KY+KE * +KE *  * -HI * -NY\n"
			   "P-00KA00GI00KE00FU00FU00FU00FU\n"
			   "-\n").getInitialState());
    StateInfo info(state,moves,-1);
    ASSERT_TRUE(info.pinned_gold.isMember
		(std::make_pair(Square(5,8),state.pieceAt(Square(6,9)))));
  }
  {
    NumEffectState state(CsaString(
			   "P1-KY *  * +KA *  * -OU-KE-KY\n"
			   "P2 *  *  * -HI *  * -KI *  * \n"
			   "P3 *  *  *  *  * -KI *  *  * \n"
			   "P4 * -FU * -FU * -FU * +HI-FU\n"
			   "P5 * -KE+KA+FU *  *  *  *  * \n"
			   "P6+FU * +FU *  *  *  *  * +FU\n"
			   "P7+KY+FU *  *  * +FU *  *  * \n"
			   "P8 *  *  * +GI *  *  *  *  * \n"
			   "P9 * +OU+GI-GI *  *  * +KE+KY\n"
			   "P+00KI00GI00KE00FU00FU00FU00FU00FU00FU00FU\n"
			   "P-00KI00FU\n"
			   "+\n").getInitialState());
    StateInfo info(state,moves,-1);
    ASSERT_TRUE(info.pinned_gold.isMember
		(std::make_pair(Square(2,2),state.pieceAt(Square(4,3)))));
  }
}


TEST_F(FeatureTest, lureSilver)
{  
  vector<Move> moves;
  {
    NumEffectState state(CsaString(
			   "P1-OU-TO *  *  * -KI * +RY * \n"
			   "P2 *  *  *  * -GI *  *  *  * \n"
			   "P3 *  *  *  *  * -KI *  *  * \n"
			   "P4 *  *  *  *  *  *  *  *  * \n"
			   "P5 *  *  *  *  *  *  *  *  * \n"
			   "P6 *  *  *  *  *  *  *  *  * \n"
			   "P7 *  *  *  *  *  *  *  *  * \n"
			   "P8 *  * +GI * +GI *  *  *  * \n"
			   "P9+OU+TO *  *  * +KI * -RY * \n"
			   "P-00AL\n"
			   "+\n").getInitialState());
    StateInfo info(state,moves,-1);
    ASSERT_TRUE(info.pinned_silver.isMember
		(std::make_pair(Square(5,7), state.pieceAt(Square(4,9)))));
    ASSERT_TRUE(info.pinned_silver.isMember
		(std::make_pair(Square(4,7), state.pieceAt(Square(4,9)))));
    ASSERT_TRUE(info.pinned_silver.isMember
		(std::make_pair(Square(6,3), state.pieceAt(Square(4,1)))));
    ASSERT_TRUE(info.pinned_silver.isMember
		(std::make_pair(Square(4,3), state.pieceAt(Square(4,1)))));
    ASSERT_EQ(4, info.pinned_silver.size());
  }
  {
    NumEffectState state(CsaString(
			   "P1-KY *  *  * -KI * -OU-KE-KY\n"
			   "P2 * -HI * -GI+KI-FU * -KI * \n"
			   "P3-FU *  *  * -FU-KA * -KA-FU\n"
			   "P4 *  *  * +GI *  * -FU-FU * \n"
			   "P5 *  * +FU *  *  *  *  *  * \n"
			   "P6+FU * -FU+KI+FU * +KE *  * \n"
			   "P7 * +FU *  *  * +RY+FU * +FU\n"
			   "P8 *  *  *  *  *  *  *  *  * \n"
			   "P9+KY *  * +OU *  *  * +KE+KY\n"
			   "P+00GI00GI00KE00FU\n"
			   "P-00FU00FU00FU00FU\n"
			   "+\n").getInitialState());
    StateInfo info(state,moves,-1);
    ASSERT_TRUE(info.pinned_silver.isMember
		(std::make_pair(Square(6,3), state.pieceAt(Square(5,1)))));
    ASSERT_TRUE(info.pinned_silver.isMember
		(std::make_pair(Square(7,3), state.pieceAt(Square(5,1)))));
  }
  {
    NumEffectState state(CsaString(
			   "P1-KY-KE * -KI *  *  *  * +RY\n"
			   "P2 *  * -GI-OU *  * -KI *  * \n"
			   "P3-FU * -FU * -FU-GI-FU * -KE\n"
			   "P4 *  *  * -FU * -FU *  * -FU\n"
			   "P5 *  * +FU *  *  *  *  *  * \n"
			   "P6+FU-RY *  *  *  *  *  *  * \n"
			   "P7 *  * +KE+FU+FU+FU+FU * +FU\n"
			   "P8+KA+KA *  *  *  *  *  *  * \n"
			   "P9+KY * +GI * +OU+KI * +KE+KY\n"
			   "P+00KY00FU00FU00FU00FU\n"
			   "P-00KI00GI\n"
			   "-\n").getInitialState());
    StateInfo info(state,moves,-1);
    ASSERT_TRUE(info.pinned_silver.isMember
		(std::make_pair(Square(7,8), state.pieceAt(Square(8,8)))));
  }
  {
    NumEffectState state(CsaString(
			   "P1-KY-KE *  *  *  *  * -KE-KY\n"
			   "P2 * -HI *  *  *  *  * -OU * \n"
			   "P3 *  *  *  *  *  *  * -FU * \n"
			   "P4-FU-KI * -FU *  * +FU * -FU\n"
			   "P5 *  * -FU * -FU * -GI *  * \n"
			   "P6+FU+HI *  *  * -GI *  * +FU\n"
			   "P7 *  * +KE+FU *  * +KE *  * \n"
			   "P8 *  * +KI *  *  * +GI+OU * \n"
			   "P9+KY *  *  *  * +KI *  * +KY\n"
			   "P+00KA00GI00FU00FU\n"
			   "P-00KA00KI00FU00FU00FU00FU00FU00FU\n"
			   "+\n").getInitialState());
    StateInfo info(state,moves,-1);
    ASSERT_TRUE(info.pinned_silver.isMember
		(std::make_pair(Square(3,6), state.pieceAt(Square(4,6)))));
  }
}

TEST_F(FeatureTest, breakThreatmate)
{
  vector<Move> moves;
  { 
    NumEffectState state(CsaString(
			   "P1+HI *  *  * -GI *  * -KE-KY\n"
			   "P2 *  *  *  *  * -OU * -KA * \n"
			   "P3 *  * -FU-FU * -FU-KI-FU-FU\n"
			   "P4 *  *  *  *  *  * -FU *  * \n"
			   "P5 * -FU+FU *  *  *  *  *  * \n"
			   "P6 *  *  *  *  *  *  *  *  * \n"
			   "P7+KY *  * +FU+FU+FU+FU * +FU\n"
			   "P8 *  * +GI-HI *  *  * +KY * \n"
			   "P9 * +KI *  * -KI+GI+OU+KE+KY\n"
			   "P+00KA00GI00KE00FU00FU00FU00FU\n"
			   "P-00KI00KE00FU\n"
			   "+\n").getInitialState());
    StateInfo info(state,moves,-1);
    info.setThreatmateAuto();
    ASSERT_EQ(record::csa::show(info.threatmate_move), "-0027KE"); // "-5949KI", 
    Move m58ke(Square(5,8),KNIGHT,BLACK);
    ASSERT_TRUE(gpsshogi::BreakThreatmate::isDefendingKing8
		(m58ke, Square(3,9), state));
  }
  {
    NumEffectState state(CsaString(
			   "P1-KY *  *  * -FU *  * -KE-KY\n"
			   "P2 *  * +HI *  * -GI-OU *  * \n"
			   "P3-FU * -KE * +TO-FU * -FU-FU\n"
			   "P4 *  * -FU *  * -KI-KA *  * \n"
			   "P5 *  *  *  *  *  *  *  *  * \n"
			   "P6 * +FU+FU+KA *  *  *  *  * \n"
			   "P7+FU+OU+GI *  *  * -NG * +FU\n"
			   "P8 * +KI * +KI *  *  *  *  * \n"
			   "P9+KY-RY *  *  *  *  * +KE+KY\n"
			   "P+00KI00FU00FU00FU00FU\n"
			   "P-00GI00KE00FU00FU00FU\n"
			   "-\n").getInitialState());
    StateInfo info(state,moves,-1);
    info.setThreatmateAuto();
    ASSERT_EQ(record::csa::show(info.threatmate_move), "+7242RY");
    Move m52gi(Square(5,2),SILVER,WHITE);
    ASSERT_TRUE(gpsshogi::BreakThreatmate::isDefendingKing8
		(m52gi, Square(3,2), state));
  }
  {
    NumEffectState state(CsaString(
			   "P1-KY+NK+KA * -KI *  *  * -KY\n"
			   "P2 *  *  *  * +TO *  * +FU * \n"
			   "P3 * +TO-FU+NK * -GI * -FU * \n"
			   "P4-FU *  *  * -FU *  *  * -FU\n"
			   "P5 *  *  * -FU-OU-UM+FU *  * \n"
			   "P6 * +HI *  * -KE *  *  * +FU\n"
			   "P7+FU-FU+KI+FU * +FU *  *  * \n"
			   "P8 *  *  *  *  * +KI *  *  * \n"
			   "P9+KY * +GI+OU+KI *  *  * +KY\n"
			   "P+00GI\n"
			   "P-00HI00GI00KE00FU00FU00FU\n"
			   "-\n").getInitialState());
    StateInfo info(state,moves,-1);
    info.setThreatmateAuto();
    ASSERT_EQ(record::csa::show(info.threatmate_move), "+0064GI");
    Move m62gi(Square(6,2),SILVER,WHITE);
    ASSERT_TRUE(gpsshogi::BreakThreatmate::isDefendingKing8
		(m62gi, Square(5,5), state));
  }
  {
    NumEffectState state(CsaString(
			   "P1-KY+TO *  *  *  *  *  * -KY\n"
			   "P2 *  *  *  *  *  *  * +RY * \n"
			   "P3-OU * -FU-FU *  *  *  * -FU\n"
			   "P4-FU-FU *  * -FU *  *  *  * \n"
			   "P5 *  *  *  *  * -HI *  *  * \n"
			   "P6 *  * +FU+UM *  *  *  *  * \n"
			   "P7+FU+FU * +FU * -UM *  * +FU\n"
			   "P8 *  * +OU+GI * -FU *  *  * \n"
			   "P9+KY+KE *  * +KI * -TO * +KY\n"
			   "P+00KI00GI00GI00KE00KE00FU00FU\n"
			   "P-00KI00KI00GI00KE00FU00FU\n"
			   "-\n").getInitialState());
    StateInfo info(state,moves,-1);
    info.setThreatmateAuto();
    ASSERT_EQ(record::csa::show(info.threatmate_move), "+2282RY");
    Move m42ke(Square(4,2),KNIGHT,WHITE);
    ASSERT_TRUE(gpsshogi::BreakThreatmate::isDefendingKing8
		(m42ke, Square(9,3), state));
  }
  {
    NumEffectState state(CsaString(
			   "P1-KY *  *  *  *  *  * -KE-KY\n"
			   "P2 *  *  *  *  * -KI * -OU * \n"
			   "P3-FU+GI+UM * -GI-KI-FU * -FU\n"
			   "P4 *  * -FU * -FU *  * -FU * \n"
			   "P5 *  *  *  *  * -FU+FU *  * \n"
			   "P6 * +GI+FU+KA+FU *  *  *  * \n"
			   "P7+FU *  *  *  * +FU *  * +FU\n"
			   "P8 * +OU-GI-TO *  * +HI *  * \n"
			   "P9+KY+KE *  *  *  *  * +KE+KY\n"
			   "P+00HI00KE00FU00FU\n"
			   "P-00KI00KI00FU00FU\n"
			   "+\n").getInitialState());
    StateInfo info(state,moves,-1);
    info.setThreatmateAuto();
    ASSERT_EQ(record::csa::show(info.threatmate_move), "-0087KI");
    Move m87hi(Square(8,7),ROOK,BLACK);
    ASSERT_TRUE(gpsshogi::BreakThreatmate::isDefendingKing8
		(m87hi, Square(8,8), state));
  }
  {
    NumEffectState state(CsaString(
			   "P1 *  *  *  *  *  * -KI-KE * \n"
			   "P2 *  *  *  * +NK *  * -OU * \n"
			   "P3 * +NY * -FU *  * -KE-FU-FU\n"
			   "P4 *  * -FU * +GI * -FU *  * \n"
			   "P5-GI *  *  * +KA-FU *  * +FU\n"
			   "P6 *  * +FU *  *  * +FU+FU * \n"
			   "P7 *  * +KI *  * +FU *  *  * \n"
			   "P8-KI+GI *  * -GI *  *  * +HI\n"
			   "P9 *  * +OU * -UM *  *  *  * \n"
			   "P+00HI00KI00KE00KY00KY00KY00FU00FU00FU00FU00FU\n"
			   "P-00FU00FU\n"
			   "+\n").getInitialState());
    StateInfo info(state,moves,-1);
    info.setThreatmateAuto();
    Move m69um(Square(5,9),Square(6,9),PBISHOP,PTYPE_EMPTY,false,WHITE);
    ASSERT_EQ(info.threatmate_move, m69um);
    Move m19hi(Square(1,8),Square(1,9),ROOK,PTYPE_EMPTY,false,BLACK);
    ASSERT_TRUE(gpsshogi::BreakThreatmate::isDefendingThreatmate
		(m19hi, m69um, state));
    ASSERT_TRUE(gpsshogi::BreakThreatmate::isDefendingThreatmate
		(Move(Square(4,9),ROOK,BLACK), m69um, state));
    ASSERT_TRUE(! gpsshogi::BreakThreatmate::isDefendingThreatmate
		(Move(Square(8,9),ROOK,BLACK), m69um, state));
    ASSERT_TRUE(! gpsshogi::BreakThreatmate::isDefendingThreatmate
		(Move(Square(3,7),BISHOP,BLACK), m69um, state));
  }
  {
    NumEffectState state(CsaString(
			   "P1-KY * +RY *  *  *  *  * +KI\n"
			   "P2 *  *  *  *  * -FU-FU *  * \n"
			   "P3-FU-FU+TO-FU * -KI * -FU-FU\n"
			   "P4 *  *  *  *  * +UM-GI * -OU\n"
			   "P5 * -KE * +FU *  *  *  *  * \n"
			   "P6 *  *  *  * +FU * +KE+FU * \n"
			   "P7+FU+FU+KE * +KI * +GI * +FU\n"
			   "P8 *  * +OU+KI *  *  *  * -RY\n"
			   "P9+KY *  *  *  *  *  *  *  * \n"
			   "P+00GI00KY00FU00FU00FU\n"
			   "P-00KA00GI00KE00KY00FU\n"
			   "-\n").getInitialState());
    StateInfo info(state,moves,-1);
    info.setThreatmateAuto();
    Move m15gi(Square(1,5),SILVER,BLACK);
    ASSERT_EQ(info.threatmate_move, m15gi);
    Move m15ke(Square(1,5),KNIGHT,WHITE);
    ASSERT_TRUE(gpsshogi::BreakThreatmate::isDefendingThreatmate
		(m15ke, m15gi, state));
  }
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
