#define USE_COMPOSIT_EVAL

#include "config.h"
#include "osl/kingEscapeMoves.h"
#include "osl/captureCheckMoveGen.h"
#include "osl/openingBook.h"
#include "osl/evalHashEffectState.h"
#include "osl/rpMoveGen.h"
#include "osl/mtdf.h"
#include "osl/moveLogProb.h"
//#include "osl/fullWidth.h"
#include "osl/otherMoveGen.h"
#include "osl/otherMoveGen.tcc"
#include "osl/simpleHashTable.h"
#include "osl/csa.h"
#include "osl/csa_time.h"

#ifdef USE_COMPOSIT_EVAL
#  include "osl/compositEvalHashEffectState.h"
#  include "osl/piecePairEval.tcc"
#  include "osl/captureCheckMoveGen.tcc"
#endif

#include <boost/static_assert.hpp>
#include <iostream>
#include <fstream>
#include <iomanip>
#include <stdexcept>

using namespace osl;

/**
   Global Params
 */
int limit;
bool usedatabase;
std::string csa_filename , csa_output , myname , opname;
bool issente;

const char* tf_string[] = { "false" , "true" };


// カテゴリ
#ifndef USE_COMPOSIT_EVAL
# ifdef USE_FULL_LOG
typedef MTDF<EvalHashEffectState,OtherMoveGenerator,
	     SimpleHashTable,MtdfRecorder,RealizationProbability,
	     KingEscapeMoves,
	     CaptureCheckMoveGenerator> MtdfCaptureCheckFullLog;
# else
typedef MTDF<EvalHashEffectState,OtherMoveGenerator,
	     SimpleHashTable,MtdfCountRecorder,RealizationProbability,
	     KingEscapeMoves,
	     CaptureCheckMoveGenerator> MtdfCaptureCheckCount;
# endif
#else /* USE_COMPOSIT_EVAL */
// カテゴリ + CompositEval
const char *pairTableFilename = "../nodist/data/sibling.pair";
# ifdef USE_FULL_LOG
typedef MTDF<CompositEvalHashEffectState,OtherMoveGenerator,
	     SimpleHashTable,MtdfRecorder,RealizationProbability,
	     KingEscapeMoves,
	     CaptureCheckMoveGenerator> MtdfPairCaptureCheckFullLog;
# else
typedef MTDF<CompositEvalHashEffectState,OtherMoveGenerator,
	     SimpleHashTable,MtdfCountRecorder,RealizationProbability,
	     KingEscapeMoves,
	     CaptureCheckMoveGenerator> MtdfPairCaptureCheckCount;
# endif
#endif /* USE_COMPOSIT_EVAL */

inline void showConfig( std::ostream& os ){
  os << "\nlimit:\t"<< limit
     << "\ndatabase:\t" << tf_string[ usedatabase ]
     << "\nfrom csa:\t" << csa_filename
     << "\noutput:\t" << csa_output
     << "\nsentegote:\t" << tf_string[ issente ]
     << "\nmy name:\t" << myname
     << "\nopponent:\t" << opname
     << std::endl;
}

struct NormalEndOfGame
{
};

#ifdef USE_COMPOSIT_EVAL
typedef CompositEvalHashEffectState::HashType HashType;
#else
typedef EvalHashEffectState::HashType HashType;
#endif

#ifdef USE_COMPOSIT_EVAL
inline void showState( CompositEvalHashEffectState& state ){
#else
inline void showState( EvalHashEffectState& state ){
#endif
  std::cerr << state << std::endl;
  std::cerr << "evaluated value = " << state.getVal() << std::endl;
}

typedef  __gnu_cxx::hash_map< HashKey ,int,__gnu_cxx::hash<HashKey> > st_type;
st_type stateTable; 
#ifdef USE_COMPOSIT_EVAL
inline int checkOccurence( CompositEvalHashEffectState& state ){
#else
inline int checkOccurence( EvalHashEffectState& state ){
#endif
  HashType key = state.getHash();
  st_type::iterator cit = stateTable.find( key );
  if( cit == stateTable.end() ){
    stateTable[ key ] = 1;
    //std::cerr << key << "\t" << 1 << std;
    return 1;
  }
  else{
    int val = stateTable[ key ];
    val++;
    stateTable[ key ] = val;
    //std::cerr << key << "\t" << val;
    return val;
  }
}
 
#ifdef USE_COMPOSIT_EVAL
inline Move getOpMove( std::ostream& output , CompositEvalHashEffectState& state , CsaTime& csaTime ){
#else
inline Move getOpMove( std::ostream& output , EvalHashEffectState& state , CsaTime& csaTime ){
#endif
  std::string line;
  std::cin >> line;
  long opThinkTime = csaTime.makeOpMove();
  output << line 
	 << "\nT" << opThinkTime << std::endl;
  std::cerr << line 
	    << "\nOp used:\t" << opThinkTime << std::endl;
  if( line == "%TORYO" ){
    std::cerr << "勝ちました" << std::endl;
    throw NormalEndOfGame();
  }
  Move opMove=csaStrToMove(line,state);
  if( checkOccurence( state ) == 4 ){
    std::cout << "%SENNICHITE" << std::endl;
    output << "%SENNICHITE" << std::endl;
    std::cerr << "千日手" << std::endl;
    throw NormalEndOfGame();
  }
  if (! state.isValidMove(opMove, true)){
    std::cerr << "相手の違法手 " << std::endl;
    throw NormalEndOfGame();
  }

  state.doMove( opMove );
  return opMove;
}


#ifdef USE_COMPOSIT_EVAL
inline void doMyMove( Move bestMove ,std::ostream& output , CompositEvalHashEffectState& state , CsaTime& csaTime ){
#else
inline void doMyMove( Move bestMove , std::ostream& output , EvalHashEffectState& state , CsaTime& csaTime ){
#endif
  std::cerr << "Chose:\t";
  csaShow(std::cerr,bestMove);    std::cerr << std::endl;
  csaShow(std::cout,bestMove);	  std::cout << std::endl;
  csaShow(output,bestMove);	  output << std::endl;

  state.doMove(bestMove);
  long myThinkTime = csaTime.makeMyMove();
  output << "T" << myThinkTime << std::endl;
  std::cerr << "Used:\t" << myThinkTime << std::endl;
  std::cerr << "Time Left:\t" << csaTime.getMyLeft() << std::endl;
}

void play(int argc,char **argv) {
  Config config(argc,argv);

  /** Set up arguemnts */
  limit=config.get_int("limit" , 1400 );
  usedatabase=config.get_int("usedatabase" , true );
  issente=config.get_int("issente" , true );

  /** Set up state */
  csa_filename=config.get_string("csafilename" , "hirate.csa" );
  CsaFile csa_file(csa_filename);
  BitSimpleState bsState = csa_file.getInitialState();

  NumEffectState neState(bsState);
  HashEffectState hState(neState);
#ifdef USE_COMPOSIT_EVAL
  CompositEvalHashEffectState state(hState);
#else
  EvalHashEffectState state(hState);
#endif
  /** Set output csa file */
  CsaTime csaTime =
    ( config.get_int("timeleft" , 1500 ) );  /** default: 25 min  */
  myname=config.get_string("myname" , "GPSSHOGI" );
  opname=config.get_string("opname" , "ROBOT" );

  csa_output=config.get_string("csaoutput" , ".csa" );
  std::ofstream output( ( opname+csaTime.getStart()+csa_output ).c_str() );

  if( issente ){
    output << "N+" << myname
	   << "\nN-" << opname << std::endl;
  }
  else{
    output << "N+" << opname
	   << "\nN-" << myname << std::endl;
  }

  output << bsState;
  
  showConfig( std::cerr );
  OpeningBook book(JOSEKIFILE);

#ifdef USE_COMPOSIT_EVAL
  /** Adjustments must be a even number */
  // 実は 0 が一番良い気がしてきた．可能性としては [0-14] くらい
  const int sameOwnerAdjustment = 2;
  const int sameOwnerAdjustmentOffBoard = 0;
  const int differentOwnerAdjustment = 2;
  const int differentOwnerAdjustmentOffBoard = 0;
  BOOST_STATIC_ASSERT( ( sameOwnerAdjustment & 0x1 ) == 0 );
  BOOST_STATIC_ASSERT( ( sameOwnerAdjustmentOffBoard & 0x1 ) == 0 );
  BOOST_STATIC_ASSERT( ( differentOwnerAdjustment & 0x1 ) == 0 );
  BOOST_STATIC_ASSERT( ( differentOwnerAdjustmentOffBoard & 0x1 ) == 0 );
  piecePairEvalTable.loadFromTextFile(pairTableFilename, 
				      sameOwnerAdjustment,
				      sameOwnerAdjustmentOffBoard,
				      differentOwnerAdjustment,
				      differentOwnerAdjustmentOffBoard
    );
#endif
  
  int stateIndex=0;
  Move opMove = MOVE_INVALID;
  /** Ready */

  /** If gote, wait for opponent move */
  if( !issente ){
    showState( state );
    std::vector<OBMove> moves=book.getMoves(stateIndex);
    opMove = getOpMove( output , state , csaTime );
    for(size_t i=0;i<moves.size();i++){
      Move move=moves[i].getMove();
      if(move==opMove){
	stateIndex=moves[i].getStateIndex();
	goto first_move_found;
      }
    }
    usedatabase=false;
  first_move_found:;
  }

  /** Start with openning book database */
  if( usedatabase ){
    for(;;){
      {
	showState( state );
	int maxWin= -1,maxIndex=0;
	std::vector<OBMove> moves = book.getMoves( stateIndex );
	if( moves.empty() ) break;

	for( size_t index = 0 ; index < moves.size() ; ++index ){
	  Move move=moves[ index ].getMove();
	  int curIndex = moves[ index ].getStateIndex();
	  int winNum = book.getWinCount( curIndex );
	  int loseNum = book.getLoseCount( curIndex );
	  std::cerr << move << "," << winNum << "/" << loseNum << std::endl;
	  if( issente ) {
	    if( winNum >= maxWin ){
	      maxWin=winNum ; maxIndex=index;
	    }
	  }
	  else {
	    if( loseNum >= maxWin ){ maxWin=winNum ; maxIndex=index; }
	  }
	}
	std::cerr << std::endl;
	Move bestMove=moves[maxIndex].getMove();
	stateIndex=moves[maxIndex].getStateIndex();
	doMyMove( bestMove , output , state , csaTime );
      }
      {/** Check if the opponent move is in OB */
	showState( state );
	std::vector<OBMove> moves=book.getMoves(stateIndex);
	opMove = getOpMove( output , state , csaTime );
	for(size_t i=0;i<moves.size();i++){
	  Move move=moves[i].getMove();
	  if(move==opMove){
	    stateIndex=moves[i].getStateIndex();
	    goto found;
	  }
	}
      }
      break;
    found:;
    }// for(;;)
  }// if( usedatabase )

  /** Out of openning book */
  std::cerr << "No more openbook database" << std::endl;

  HashType myLastMoveStateHash;
  bool myLastMoveThreatKing = false;

  for(;;){
    showState( state );
    {
      //sennnichite
      SimpleHashTable table(10000000,50);
      if( checkOccurence( state ) == 3 ){
	if( myLastMoveThreatKing ){
	  /** 王手つきの千日手 */
	  if( issente ){ table.recordUpperBound( myLastMoveStateHash , limit ,
						 MoveLogProb(MOVE_INVALID,0) ,
						 -4000000 ); }
	  else{ table.recordLowerBound( myLastMoveStateHash , limit ,
					MoveLogProb(MOVE_INVALID,0),
					4000000 ); }
	}
      }

      MtdfCountRecorder recorder;
#ifdef USE_COMPOSIT_EVAL
      MtdfPairCaptureCheckCount mtdfSearcher(state,recorder,&table);
#else
      MtdfCaptureCheckCount mtdfSearcher(state,recorder,&table);
#endif
      
      Move bestMove =
	mtdfSearcher.computeBestMoveIteratively(limit,opMove,200,600,2000000);
      if ((bestMove == MOVE_INVALID)
	  || (! state.isValidMove(bestMove, true)))
	{
	  std::cout << "%TORYO" << std::endl;
	  std::cerr << "負けました" << std::endl;
	  throw NormalEndOfGame();
	}
      doMyMove( bestMove , output , state , csaTime );
      if( issente ){ myLastMoveThreatKing = state.template kingCanBeCaptured<WHITE>(); }
      else{ myLastMoveThreatKing = state.template kingCanBeCaptured<BLACK>(); }
      myLastMoveStateHash = state.getHash();
    }// 敵の指手を待つ間にテーブルのdestruct をしておくためのblock

    // opponent
    showState( state );
    opMove = getOpMove( output , state , csaTime );
  }
}


int main(int argc, char **argv)
{
  // instance の destructor 呼出を保証するため，
  // exit は使わずに return で帰るのが基本
  // その分深いところからの脱出は面倒になるが，
  // この場合は例外を使えば良い。
  try
  {
    play(argc, argv);
  }
  catch (NormalEndOfGame&)
  {
  }
  catch (std::exception& e)
  {
    std::cerr << e.what() << "\n";
    return 1;
  }
  catch (...)
  {
    std::cerr << "unknown exception \n";
    return 1;
  }
  return 0;
}


// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
