#include <iostream>
#include <fstream>
#include <iomanip>
#include <map>
#include <set>
#include <algorithm>
#include <ext/hash_map>
#include <ext/hash_set>
#include <osl/openingBook.h>
#include <osl/eval.h>
#include <osl/hash.h>
#include <osl/rpMoveGen.h>
#include <osl/doAllMoves.h>
#include <osl/mtdf.h>
using namespace osl;

typedef HashState<BitSimpleState,HashKey> SimpleHashState;
typedef EvalState<SimpleHashState,PieceEval<SimpleHashState> > SimpleEvalState;

template<class State>
class FWMoveGen{
  FWAction<State> action;
public:
  FWMoveGen(State & state,int limit):action(){
    DoAllMoves<State,FWAction>::doMoves(state,state.getTurn(),action);
  }
  MoveLogProb* begin() { return action.begin(); }
  MoveLogProb* end() { return action.end(); }
  size_t size() const { return action.size(); }
  MoveLogProb& operator[]( size_t index ){ return action[index]; }
  
};
int main(){
  BitSimpleState state(HIRATE);
  SimpleHashState hState(state);
  SimpleEvalState eState(hState);

  OpeningBook book(JOSEKIFILE);
  int stateIndex=0;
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
  for(;;){
    std::cerr << eState << std::endl;
    std::cerr << "evaluated value =" << eState.getVal() << std::endl;
    MTDF<SimpleEvalState,FWMoveGen<SimpleEvalState> > mtdfSearcher(eState);
    Move bestMove=mtdfSearcher.getBestMove(500);
    csaShow(std::cout,bestMove); std::cout << std::endl;
    eState.doMove(bestMove);
    // opponent
    std::string line;
    std::cin >> line;
    Move opMove=csaStrToMove(line,eState);
    eState.doMove(opMove);
  }
}
