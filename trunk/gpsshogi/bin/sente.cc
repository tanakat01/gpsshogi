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
#include "config.h"
using namespace osl;

typedef EffectState<BitSimpleState,NumSimpleEffectTable<BitSimpleState> > NumEffectState;
typedef HashState<NumEffectState,HashKey> HashEffectState;
typedef EvalState<HashEffectState,PieceEval> EvalHashEffectState;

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
int main(int argc,char **argv){
  Config config(argc,argv);
  BitSimpleState state(HIRATE);
  NumEffectState neState(state);
  HashEffectState hState(neState);
  EvalHashEffectState eState(hState);

  int limit=config.get_int("limit");
  bool usedatabase=(config.get_int("usedatabase")!=0);
  std::cerr << limit << std::endl;
  OpeningBook book(JOSEKIFILE);
  int stateIndex=0;
  if( usedatabase ){
    for(;;){
      {
	std::cerr << eState << std::endl;
	std::cerr << "evaluated value =" << eState.getVal() << std::endl;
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
	eState.doMove(bestMove);
      }
      {
	std::cerr << eState << std::endl;
	std::cerr << "evaluated value = " << eState.getVal() << std::endl;
	std::vector<OBMove> moves=book.getMoves(stateIndex);
	std::string line;
	std::cin >> line;
	Move opMove=csaStrToMove(line,eState);
	eState.doMove(opMove);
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
    std::cerr << eState << std::endl;
    std::cerr << "evaluated value =" << eState.getVal() << std::endl;
    MTDF<EvalHashEffectState,FWMoveGen<EvalHashEffectState> > mtdfSearcher(eState);
    Move bestMove=mtdfSearcher.getBestMove(limit);
    csaShow(std::cout,bestMove); std::cout << std::endl;
    eState.doMove(bestMove);
    // opponent
    std::string line;
    std::cin >> line;
    Move opMove=csaStrToMove(line,eState);
    eState.doMove(opMove);
  }
}
