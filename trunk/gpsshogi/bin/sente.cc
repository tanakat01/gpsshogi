#include <iostream>
#include <fstream>
#include <iomanip>
#include <map>
#include <set>
#include <algorithm>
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
#include "config.h"
using namespace osl;


/**
   Global Params
 */
int limit;
bool usedatabase;
std::string csa_filename;
bool issente;

const char* tf_string[] = { "false" , "true" };

typedef MTDF<EvalHashEffectState,FWMoveGen<EvalHashEffectState>,
	     SimpleHashTable,MtdfRecorder,RealizationProbability,
	     KingEscapeMoves<EvalHashEffectState>,
	     CaptureCheckAction<EvalHashEffectState> > MtdfCaptureCheckFullLog;
typedef MTDF<EvalHashEffectState,FWMoveGen<EvalHashEffectState>,
	     SimpleHashTable,MtdfCountRecorder,RealizationProbability,
	     KingEscapeMoves<EvalHashEffectState>,
	     CaptureCheckAction<EvalHashEffectState> > MtdfCaptureCheckCount;

void showConfig( std::ostream& os )
{
  os << "\nlimit:\t"<< limit
     << "\ndatabase:\t" << tf_string[ usedatabase ]
     << "\nfrom csa:\t" << csa_filename
     << "\nsentegote:\t" << tf_string[ issente ]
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
  EvalHashEffectState state(hState);

  showConfig( std::cerr );
  OpeningBook book(JOSEKIFILE);
  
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
	csaShow(std::cout,bestMove); std::cout << std::endl;
	stateIndex=moves[maxIndex].getStateIndex();
	state.doMove(bestMove);
      }
      {/** Check if the opponent move is in OB */
	std::cerr << state << std::endl;
	std::cerr << "evaluated value = " << state.getVal() << std::endl;
	std::vector<OBMove> moves=book.getMoves(stateIndex);
	std::string line;
	std::cin >> line;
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
    SimpleHashTable table(10000000,50);
    MtdfCountRecorder recorder;
    MtdfCaptureCheckCount mtdfSearcher(state,recorder,&table);
    Move bestMove =
      mtdfSearcher.computeBestMoveIteratively(limit,lastMove,1000,200);
    if( bestMove == MOVE_INVALID ){
      std::cout << "%TORYO" << std::endl;
      std::cerr << "Makechai Masita" << std::endl;
      exit(0);
    }
    std::cerr << "Chose:\t";
    csaShow(std::cerr,bestMove);
    std::cerr << std::endl;

    csaShow(std::cout,bestMove);
    std::cout << std::endl;
    state.doMove(bestMove);
    std::cerr << state << std::endl;
    std::cerr << "evaluated value =" << state.getVal() << std::endl;
    // opponent
    std::string line;
    std::cin >> line;
    std::cerr << "Got:\t" << line << std::endl;
    Move opMove=csaStrToMove(line,state);
    lastMove = opMove;
    state.doMove(opMove);
  }
}
