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
using namespace osl;


int main(){
  BitSimpleState state(HIRATE);
  OpeningBook book("/home/ktanaka/work/osl/sample/joseki.dat");
  int stateIndex=0;
  PieceEval pieceEval;
  for(;;){
    {
      std::cerr << state << std::endl;
      std::cerr << "É¾²ÁÃÍ = " << pieceEval.eval(state) << std::endl;
      int maxWin= -1,maxIndex=0;
      std::vector<OBMove> moves=book.getMoves(stateIndex);
      if(moves.size()==0) break;
      for(int i=0;i<moves.size();i++){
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
      std::cerr << "É¾²ÁÃÍ = " << pieceEval.eval(state) << std::endl;
      std::vector<OBMove> moves=book.getMoves(stateIndex);
      std::string line;
      std::cin >> line;
      Move opMove=csaStrToMove(line,state);
      state.doMove(opMove);
      for(int i=0;i<moves.size();i++){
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
