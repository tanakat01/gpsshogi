#define USE_COMPOSIT_EVAL

#include "config.h"
#include "osl/kingEscapeMoves.h"
#include "osl/captureCheckMoveGen.h"
#include "osl/openingBook.h"
#include "osl/evalHashEffectState.h"
#include "osl/rpMoveGen.h"
#include "osl/mtdf.h"
#include "osl/moveLogProb.h"
#include "osl/fullWidth.h"
#include "osl/simpleHashTable.h"
#include "osl/csa.h"

#ifdef USE_COMPOSIT_EVAL
#  include "osl/compositEvalHashEffectState.h"
#  include "osl/eval.tcc"
#  include "osl/pieceEval.tcc"
#  include "osl/piecePairEval.tcc"
#  include "osl/captureCheckMoveGen.tcc"
#endif

#include <iostream>
#include <fstream>
#include <iomanip>
#include <boost/static_assert.hpp>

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
typedef MTDF<EvalHashEffectState,FWMoveGen,
	     SimpleHashTable,MtdfRecorder,RealizationProbability,
	     KingEscapeMoves,
	     CaptureCheckAction> MtdfCaptureCheckFullLog;
# else
typedef MTDF<EvalHashEffectState,FWMoveGen,
	     SimpleHashTable,MtdfCountRecorder,RealizationProbability,
	     KingEscapeMoves,
	     CaptureCheckAction> MtdfCaptureCheckCount;
# endif
#else /* USE_COMPOSIT_EVAL */
// カテゴリ + CompositEval
const char *pairTableFilename = "../nodist/data/sibling.pair";
# ifdef USE_FULL_LOG
typedef MTDF<CompositEvalHashEffectState,FWMoveGen,
	     SimpleHashTable,MtdfRecorder,RealizationProbability,
	     KingEscapeMoves,
	     CaptureCheckAction> MtdfPairCaptureCheckFullLog;
# else
typedef MTDF<CompositEvalHashEffectState,FWMoveGen,
	     SimpleHashTable,MtdfCountRecorder,RealizationProbability,
	     KingEscapeMoves,
	     CaptureCheckAction> MtdfPairCaptureCheckCount;
# endif
#endif /* USE_COMPOSIT_EVAL */

void showConfig( std::ostream& os )
{
  os << "\nlimit:\t"<< limit
     << "\ndatabase:\t" << tf_string[ usedatabase ]
     << "\nfrom csa:\t" << csa_filename
     << "\noutput:\t" << csa_output
     << "\nsentegote:\t" << tf_string[ issente ]
     << "\nmy name:\t" << myname
     << "\nopponent:\t" << opname
     << std::endl;
}

int main(int argc,char **argv){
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
  csa_output=config.get_string("csaoutput" , "output.csa" );
  std::ofstream output( csa_output.c_str() );

  myname=config.get_string("myname" , "GPSSHOGI" );
  opname=config.get_string("opname" , "ROBOT" );

  if( issente ){
    output << "+" << myname
	   << "\n-" << opname << std::endl;
  }
  else{
    output << "+" << opname
	   << "\n-" << myname << std::endl;
  }

  output << state;
  
  showConfig( std::cerr );
  OpeningBook book(JOSEKIFILE);

#ifdef USE_COMPOSIT_EVAL
  /** Adjustments must be a even number */
  // 実は 0 が一番良い気がしてきた．可能性としては [0-14] くらい
  const int sameOwnerAdjustment = 0;
  const int sameOwnerAdjustmentOffBoard = 0;
  const int differentOwnerAdjustment = 0;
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
  Move lastMove = MOVE_INVALID;
  /** Ready */

  /** If gote, wait for opponent move */
  if( !issente ){
    std::cerr << state << std::endl;
    std::cerr << "evaluated value = " << state.getVal() << std::endl;
    std::vector<OBMove> moves=book.getMoves(stateIndex);
    std::string line;
    std::cin >> line;
    output << line;
    Move opMove=csaStrToMove(line,state);
    lastMove = opMove;
    state.doMove(opMove);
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

  if( usedatabase ){
    for(;;){
      {
	std::cerr << state << std::endl;
	std::cerr << "evaluated value =" << state.getVal() << std::endl;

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
	      std::cerr << "best!\t" << winNum << "\t" << index << std::endl;
	    }
	  }
	  else {
	    if( loseNum >= maxWin ){ maxWin=winNum ; maxIndex=index; }
	  }
	}
	std::cerr << std::endl;
	Move bestMove=moves[maxIndex].getMove();
	csaShow(std::cout,bestMove);
	csaShow(output,bestMove);
	std::cout << std::endl;
	stateIndex=moves[maxIndex].getStateIndex();
	state.doMove(bestMove);
      }
      {/** Check if the opponent move is in OB */
	std::cerr << state << std::endl;
	std::cerr << "evaluated value = " << state.getVal() << std::endl;
	std::vector<OBMove> moves=book.getMoves(stateIndex);
	std::string line;
	std::cin >> line;
	output << line;
	Move opMove=csaStrToMove(line,state);
	lastMove = opMove;
	state.doMove(opMove);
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
  std::cerr << "No more openbook database" << std::endl;
  for(;;){
    std::cerr << state << std::endl;
    std::cerr << "evaluated value =" << state.getVal() << std::endl;
    {
      SimpleHashTable table(10000000,50);
      MtdfCountRecorder recorder;
#ifdef USE_COMPOSIT_EVAL
      MtdfPairCaptureCheckCount mtdfSearcher(state,recorder,&table);
#else
      MtdfCaptureCheckCount mtdfSearcher(state,recorder,&table);
#endif
      Move bestMove =
	mtdfSearcher.computeBestMoveIteratively(limit,lastMove,200,1000);
      if ((bestMove == MOVE_INVALID)
	  || (! state.isValidMove(bestMove, true)))
      {
	std::cout << "%TORYO" << std::endl;
	std::cerr << "負けました" << std::endl;
	exit(0);
      }
      std::cerr << "Chose:\t";
      csaShow(std::cerr,bestMove);
      std::cerr << std::endl;
      csaShow(std::cout,bestMove);
      std::cout << std::endl;
      csaShow(output,bestMove);

      state.doMove(bestMove);
      std::cerr << state << std::endl;
      std::cerr << "evaluated value =" << state.getVal() << std::endl;

      // 敵の指手を待つ間にテーブルのdestruct をしておくためのblock
    }
    // opponent
    std::string line;
    std::cin >> line;
    output << line;
    std::cerr << "Got:\t" << line << std::endl;
    if( line == "%TORYO" ){
      std::cerr << "勝ちました" << std::endl;
      exit(0);
    }
    Move opMove=csaStrToMove(line,state);
    lastMove = opMove;
    if (! state.isValidMove(opMove, true))
      return 1;
    state.doMove(opMove);
  }
}
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
