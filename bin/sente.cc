#define USE_COMPOSIT_EVAL
#define CHECKMATE_DEFAULT_TOTAL_NODE_LIMIT 3000000

#include "config.h"
#include "osl/game_playing/winCountTracer.h"
#include "osl/search/mtdf.h"
#include "osl/search/mtdf.tcc"
#include "osl/search/timeControl.h"
#include "osl/search/nullWindowSearch.tcc"
#include "osl/search/simpleHashTable.h"
#include "osl/search/simpleHashRecord.h"
#include "osl/search/analyzer/tableAnalyzer.h"
#include "osl/category/standardMoveGenerator.h"
#include "osl/record/opening/openingBook.h"
#include "osl/record/csaRecord.h"
#include "osl/move_classifier/pawnDropCheckmate.h"
#include "osl/move_classifier/moveAdaptor.h"
#include "osl/record/kanjiPrint.h"
#include "osl/state/evalHashEffectState.h"
#include "osl/game_playing/csaTime.h"
#include "osl/effect_util/effectUtil.h"

#ifdef USE_COMPOSIT_EVAL
#  include "osl/state/compositEvalHashEffectState.h"
#endif

#include "osl/stl/hash_map.h"

#include <boost/static_assert.hpp>
#include <iostream>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/time.h>
#include <unistd.h>
#include <errno.h>

// 相手の考慮時間に読む時は外したほうがよいかもしれない
#define SHOW_ANALYSES_OF_SEARCH

using namespace osl;
using namespace osl::record;
using namespace osl::record::opening;
using namespace osl::game_playing;

/**
   Global Params
*/
int limit;
bool usedatabase;
std::string csa_filename, csa_output, myname, opname;
bool issente;
bool useKanjiPrint = false;
int searchNodeLimit = 600000;
int random_opening = 10;

const char* tf_string[] = { "false", "true" };


// カテゴリ
#ifndef USE_COMPOSIT_EVAL
# ifdef USE_FULL_LOG
typedef MTDF<EvalHashEffectState,StandardMoveGenerator,
	     SimpleHashTable,MtdfRecorder,RealizationProbability> MtdfFullLog;
typedef MtdfFullLog mtdf_t;
# else
typedef MTDF<EvalHashEffectState,StandardMoveGenerator,
	     SimpleHashTable,CountRecorder,RealizationProbability> mtdf_t;
SimpleHashTable,CountRecorder,RealizationProbability> Count;
typedef Count mtdf_t;
# endif
#else /* USE_COMPOSIT_EVAL */
// カテゴリ + CompositEval
const char *pairTableFilename = OSL_DATADIR "sibling-defense.pair";
# ifdef USE_FULL_LOG
typedef MTDF<CompositEvalHashEffectState,StandardMoveGenerator,
	     SimpleHashTable,MtdfRecorder,RealizationProbability> MtdfPairFullLog;
typedef MtdfPairFullLog mtdf_t;
# else
typedef MTDF<CompositEvalHashEffectState,StandardMoveGenerator,
	     SimpleHashTable,CountRecorder,RealizationProbability> MtdfPairCount;
typedef MtdfPairCount mtdf_t;
# endif
#endif /* USE_COMPOSIT_EVAL */

void showConfig(std::ostream& os){
  os << "\nlimit:\t"<< limit
     << "\nnodelimit:\t"<< searchNodeLimit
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
typedef CompositEvalHashEffectState state_t;
#else
typedef EvalHashEffectState state_t;
#endif
typedef state_t::HashType HashType;

void showState(state_t& state)
{
  if (useKanjiPrint)
    {
      KanjiPrint printer(std::cerr);
      printer.print(state);
    }
  else
    std::cerr << state << std::endl;
  std::cerr << "evaluated value = " << state.getVal() << std::endl;
}

typedef hash_map<HashKey,int> st_type;
st_type stateTable; 
int checkOccurence(state_t& state)
{
  HashType key = state.getHash();
  return ++stateTable[key];
}
 
Move getOpMove(std::ostream& output, state_t& state, CsaTime& csaTime)
{
  using namespace osl::move_classifier;
  std::string line;
  std::cin >> line;
  long opThinkTime = csaTime.makeOpMove();
  output << line 
	 << "\nT" << opThinkTime << std::endl << std::flush;
  std::cerr << line 
	    << "\nOp used:\t" << opThinkTime 
	    << " (" << csaTime.getOpLeft() << ")"
	    << std::endl;
  if (csaTime.getOpLeft() <= 0)
    std::cerr << "相手の時間切れ?" << std::endl;
  if (line == "%TORYO") {
    std::cerr << "勝ちました" << std::endl;
    throw NormalEndOfGame();
  }
  Move opMove=csa::strToMove(line,state);
  if (! state.isValidMove(opMove, true)) {
    std::cout << "%KACHI" << std::endl << std::flush;
    output << "%KACHI" << std::endl << std::flush;
    std::cerr << "相手の違法手" << std::endl;
    throw NormalEndOfGame();
  }
  if (PlayerMoveAdaptor<PawnDropCheckmate>::isMember(state, opMove)) {
    std::cout << "%KACHI" << std::endl << std::flush;
    output << "%KACHI" << std::endl << std::flush;
    std::cerr << "相手の打歩詰反則" << std::endl;
    throw NormalEndOfGame();
  }

  ApplyMoveOfTurn::doMove(state, opMove);

  if (EffectUtil::isKingInCheck(alt(state.getTurn()), state))
  {
    std::cout << "%KACHI" << std::endl << std::flush;
    output << "%KACHI" << std::endl << std::flush;
    std::cerr << "相手の王手非回避" << std::endl;
    throw NormalEndOfGame();
  }

  if(checkOccurence(state) == 4){
    std::cout << "%SENNICHITE" << std::endl << std::flush;
    output << "%SENNICHITE" << std::endl << std::flush;
    std::cerr << "千日手" << std::endl;
    throw NormalEndOfGame();
  }
  return opMove;
}


void doMyMove(Move bestMove, std::ostream& output, state_t& state, CsaTime& csaTime)
{
  std::cerr << "Chose:\t";
  csaShow(std::cerr,bestMove);    std::cerr << std::endl;
  csaShow(std::cout,bestMove);	  std::cout << std::endl << std::flush;
  csaShow(output,bestMove);	  output << std::endl << std::flush;

  ApplyMoveOfTurn::doMove(state, bestMove);
  long myThinkTime = csaTime.makeMyMove();
  output << "T" << myThinkTime << std::endl << std::flush;
  std::cerr << "Used:\t" << myThinkTime << std::endl;
  std::cerr << "Time Left:\t" << csaTime.getMyLeft() << std::endl;
}

void
playWithDatabase (OpeningBookTracer& tracer,
		  std::ostream& output,
		  state_t& state,
		  CsaTime& csaTime,
		  Move& opMove)
{
  for(;;)
    {
      const Move nextMove = tracer.selectMove();
      if (nextMove == Move::PASS())
	break;
      doMyMove(nextMove, output, state, csaTime);
      tracer.update(nextMove);
      
      showState(state);
      
      opMove = getOpMove(output, state, csaTime);
      tracer.update(opMove);
      /** Check if the opponent move is in OB */
      if (tracer.isOutOfBook())
	break;
    }
}

void
play(int argc,char **argv) 
{
  Config config(argc,argv);

  /** Set up arguemnts */
  limit=config.get_int("limit", 1400);
  usedatabase=config.get_int("usedatabase", true);
  issente=config.get_int("issente", true);
  useKanjiPrint = config.get_int("usekanjiprint", false);
  searchNodeLimit = config.get_int("nodelimit", 1600000);
  random_opening = config.get_int("random_opening", 10);

  /** Set up state */
  csa_filename=config.get_string("csafilename", OSL_DATADIR "hirate.csa");
  CsaFile csa_file(csa_filename);
  SimpleState bsState = csa_file.getInitialState();
  {
    vector<Move> moves = csa_file.getRecord().getMoves();
    for (size_t i=0; i<moves.size(); ++i)
      {
	if (bsState.isValidMove(moves[i]))
	  ApplyMoveOfTurn::doMove(bsState, moves[i]);
	else
	  {
	    std::cerr << "invalid move " << i << " " << moves[i] << "\n";
	    break;
	  }
      }
  }

  NumEffectState neState(bsState);
  HashEffectState hState(neState);
  state_t state(hState);
  /** Set output csa file */
  CsaTime csaTime
    (config.get_int("timeleft", 1500),
     config.get_int("optimeleft", 1500));  /** default: 25 min  */
  myname=config.get_string("myname", "GPSSHOGI");
  opname=config.get_string("opname", "ROBOT");

  csa_output=config.get_string("csaoutput", ".csa");

  struct stat outDirState;
  if (stat (opname.c_str (), &outDirState))
    {
      if (errno == ENOENT)
	{
	  if (mkdir (opname.c_str (), 0777))
	    {
	      perror("could not create directory for kifu");
	      exit (1);
	    }
	}
    }
  if (!S_ISDIR (outDirState.st_mode))
    {
      std::cerr << "hoge\n";
    }

  std::string output_filename(opname+"/"+csaTime.getStart()+csa_output);
  std::ofstream output(output_filename.c_str());

  if(issente)
    {
      output << "N+" << myname
	     << "\nN-" << opname << std::endl;
    }
  else
    {
      output << "N+" << opname
	     << "\nN-" << myname << std::endl;
    }

  output << bsState;
  
  showConfig(std::cerr);
  WinCountBook book(OSL_DATADIR "joseki.dat");
  WinCountTracer tracer(book, true, random_opening);

#ifdef USE_COMPOSIT_EVAL
  eval::Piece_Pair_Eval_Table.loadFromBinaryFile(pairTableFilename);
#endif
  
  /* 途中で中断して，再開した時には不利になるが，後で全面的に書き直し予定なので気にしない */
  Move opMove = Move::PASS();
  /** Ready */

  /** If gote (and sente turn), wait for opponent move */
  if (issente ^ (state.getTurn() == BLACK))
    {
      showState(state);
      opMove = getOpMove(output, state, csaTime);
      tracer.update(opMove);
      if (tracer.isOutOfBook())
	usedatabase = false;
    }

  /** Start with openning book database */
  if (usedatabase)
    {
      playWithDatabase (tracer, output, state, csaTime, opMove);
    }// if(usedatabase)

  /** Out of openning book */
  std::cerr << "No more openbook database" << std::endl;

  HashType myLastMoveStateHash;
  bool myLastMoveThreatKing = false;

  for(;;){
    showState(state);
    {
      SimpleHashTable table(10000000,-5,true);
      const Player turn = state.getTurn();
      assert(turn == (issente ? BLACK : WHITE));
      //sennnichite
      if(checkOccurence(state) == 3)
	{
	  if (myLastMoveThreatKing)
	    {
	      /** 王手つきの千日手 */
	      SimpleHashRecord *record = table.allocate(myLastMoveStateHash,limit);
	      record->setUpperBound(turn, search::SearchTable::CheckmateSpecialDepth,
				    MoveLogProb(Move::PASS(), 100),
				    mtdf_t::winValue(alt(turn)));
	    }
	}
      
      /* USE_FULL_LOGでも問題ないかどうか要チェック */
      SearchRecorder recorder;
      mtdf_t mtdfSearcher(state,table,recorder);
      const int curTimeLimit = 
	search::TimeControl::secondsForThisMove(csaTime.getMyLeft());
      Move bestMove =
	mtdfSearcher.computeBestMoveIteratively(limit,opMove,200,600,searchNodeLimit,
						misc::RealTime(curTimeLimit));
      if ((bestMove == Move::PASS())
	  || (! state.isValidMove(bestMove, true)))
	{
	  std::cout << "%TORYO" << std::endl << std::flush;
	  output << "%TORYO" << std::endl << std::flush;
	  std::cerr << "負けました" << std::endl;
	  throw NormalEndOfGame();
	}
      
#ifdef SHOW_ANALYSES_OF_SEARCH
      // 自分の候補手をを表示
      // 読みぬけが無いか確認
      TableAnalyzer analyzer(table,std::cerr);
      analyzer.examineTopLevel(state, 5);
#endif
      
      doMyMove(bestMove, output, state, csaTime);
      myLastMoveThreatKing = 
	EffectUtil::isKingInCheck(state.getTurn(), state);
      myLastMoveStateHash = state.getHash();

#ifdef SHOW_ANALYSES_OF_SEARCH
      // 相手の応手の予想を表示
      // 読みぬけが無いか確認
      analyzer.examineUpperBounds(state, 5);
#endif
    }// 敵の指手を待つ間にテーブルのdestruct をしておくためのblock

    // opponent
    showState(state);
    opMove = getOpMove(output, state, csaTime);
  }
}


int main(int argc, char **argv)
{
  srandom(time(0));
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
