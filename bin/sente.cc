#include <iostream>
#include <fstream>
#include <iomanip>
#include <map>
#include <set>
#include <algorithm>
//#include <boost/thread/thead.hpp>
//#include <ext/hash_map>
//#include <ext/hash_set>
#include <osl/openingBook.h>
#include <osl/eval.h>
#include <osl/hash.h>
#include <osl/numSimpleEffect.h>
#include <osl/rpMoveGen.h>
#include <osl/doAllMoves.h>
#include <osl/mtdf.h>
#include <osl/csa.h>
#include "config.h"
using namespace osl;

typedef EffectState<BitSimpleState,NumSimpleEffectTable<BitSimpleState> > NumEffectState;
typedef HashState<NumEffectState,HashKey> HashEffectState;
typedef EvalState<HashEffectState,PieceEval> EvalHashEffectState;

/**
   Global Params
 */
int limit;
bool usedatabase;
std::string csa_filename;
bool issente;

template<class State>
class FWMoveGen{
  FWAction<State> action;
public:
  FWMoveGen(State & state,int limit):action(limit){
    DoAllMoves<State,FWAction>::doMoves(state,state.getTurn(),action);
  }
  MoveLogProb* begin() { return action.begin(); }
  MoveLogProb* end() { return action.end(); }
  size_t size() const { return action.size(); }
  const MoveLogProb& operator[]( size_t index ){ return action[index]; }
  
};

const char* tf_string[] = { "false" , "true" };


void showConfig( std::ostream& os )
{
  os << "\nlimit:\t"<< limit
     << "\ndatabase:\t" << tf_string[ usedatabase ]
     << "\n\nfrom csa:\t" << csa_filename
     << "\nsentegote:\t" << tf_string[ issente ]
     << std::endl;
}

int main(int argc,char **argv){
  Config config(argc,argv);

  /** Set up arguemnts */
  limit=config.get_int("limit" , 2500 );
  usedatabase=config.get_int("usedatabase" , true );
  issente=config.get_int("issente" , true );

  /** Set up state */
#if 0
  csa_filename=config.get_string("csafilename" , "" );
  CsaFile csa_file(csa_filename);
#endif
  BitSimpleState bsState( HIRATE );
  NumEffectState neState(bsState);
  HashEffectState hState(neState);
  EvalHashEffectState state(hState);

  showConfig(std::cerr);

  OpeningBook book(JOSEKIFILE);
  int stateIndex=0;
  if( usedatabase ){
    for(;;){
      {
	std::cerr << state << std::endl;
	std::cerr << "evaluated value =" << state.getVal() << std::endl;
	int maxWin= -1,maxIndex=0;
	std::vector<OBMove> moves=book.getMoves(stateIndex);
	if(moves.size()==0) break;
	for(size_t i=0;i<moves.size();i++){
	  Move move=moves[i].getMove();
	  int index1=moves[i].getStateIndex();
	  int w=book.getWinCount(index1);
	  int l=book.getLoseCount(index1);
	  std::cerr << move << "," << w << "/" << l << std::endl;
	  if(w>=maxWin){maxWin=w; maxIndex=i;}
	}
	std::cerr << std::endl;
	Move bestMove=moves[maxIndex].getMove();
	csaShow(std::cout,bestMove); std::cout << std::endl;
	stateIndex=moves[maxIndex].getStateIndex();
	state.doMove(bestMove);
      }
      {
	std::cerr << state << std::endl;
	std::cerr << "evaluated value = " << state.getVal() << std::endl;
	std::vector<OBMove> moves=book.getMoves(stateIndex);
	std::string line;
	std::cin >> line;
	Move opMove=csaStrToMove(line,state);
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
    }
  }
  std::cerr << "No more openbook database" << std::endl;
  for(;;){
    std::cerr << state << std::endl;
    std::cerr << "evaluated value =" << state.getVal() << std::endl;
    MTDF<EvalHashEffectState,FWMoveGen<EvalHashEffectState> > mtdfSearcher(state);
    Move bestMove=mtdfSearcher.getBestMove(limit);
    csaShow(std::cout,bestMove); std::cout << std::endl;
    state.doMove(bestMove);
    // opponent
    std::string line;
    std::cin >> line;
    Move opMove=csaStrToMove(line,state);
    state.doMove(opMove);
  }
}
