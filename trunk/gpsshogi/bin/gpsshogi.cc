#define USE_COMPOSIT_EVAL
#define CHECKMATE_DEFAULT_TOTAL_NODE_LIMIT 3000000

#include "osl/search/mtdf.h"
#include "osl/search/mtdf.tcc"
#include "osl/search/nullWindowSearch.tcc"
#include "osl/search/simpleHashTable.h"
#include "osl/search/simpleHashRecord.h"
#include "osl/search/analyzer/tableAnalyzer.h"
#include "osl/category/standardMoveGenerator.h"
#include "osl/move_classifier/moveAdaptor.h"
#include "osl/move_classifier/safeMove.h"
#include "osl/record/openingBook.h"
#include "osl/record/psn.h"
#include "osl/record/csa.h"
#include "osl/evalHashEffectState.h"
#include "osl/csa_time.h"
#include "osl/real_time.h"
#include "osl/effectUtil.h"
#include "osl/doUndoMoveStack.h"
#include "osl/stl/hash_map.h"

#ifdef USE_COMPOSIT_EVAL
#  include "osl/compositEvalHashEffectState.h"
#endif

#include <boost/static_assert.hpp>
#include <iostream>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <cstdlib>
#include <unistd.h>

using namespace osl;
using namespace osl::record;
using namespace osl::record::opening;
;
using namespace osl::move_classifier;

/**
   Global Params
 */
int limit = 2000;
bool usedatabase = true;
std::string csa_output;
std::string myname="GPSSHOGI";
std::string opname="HUMAN";

bool issente = false;
int searchNodeLimit = 1000000;

const char* tf_string[] = { "false", "true" };

// カテゴリ
#ifndef USE_COMPOSIT_EVAL
typedef MTDF<EvalHashEffectState,StandardMoveGenerator,
	     SimpleHashTable,CountRecorder,RealizationProbability> mtdf_t;
	     SimpleHashTable,CountRecorder,RealizationProbability> Count;
typedef Count mtdf_t;
#else /* USE_COMPOSIT_EVAL */
// カテゴリ + CompositEval
std::string pairTableFilename = OSL_DATADIR "sibling-attack.pair";
typedef MTDF<CompositEvalHashEffectState,StandardMoveGenerator,
	     SimpleHashTable,CountRecorder,RealizationProbability> MtdfPairCount;
typedef MtdfPairCount mtdf_t;
#endif /* USE_COMPOSIT_EVAL */

struct NormalEndOfGame
{
};

#ifdef USE_COMPOSIT_EVAL
  typedef CompositEvalHashEffectState state_t;
#else
  typedef EvalHashEffectState state_t;
#endif

class RepetitionCount
{
public:
  typedef  osl::hash_map<HashKey,int> table_t;
private:
  table_t table;
public:
  int addOccurrence(const HashKey& key)
  {
    return ++table[key];
  }
  int countOccurrence(const HashKey& key) const
  {
    table_t::const_iterator pos = table.find(key);
    return (pos != table.end()) ? pos->second : 0;
  }
  void removeOccurrence(const HashKey& key)
  {
    --table[key];
  }
};

/**
 * State と定跡の状態などを一元管理
 */
class GameState
{
public:
  typedef DoUndoMoveStack<HashEffectState> lock_stack_t;
private:
  HashEffectState state;
  RepetitionCount counter;
  OpeningBookTracer tracer;
  lock_stack_t moveStack;
  std::stack<int> bookStack;
  std::stack<HashKey> hashStack;
  int moves;
public:
  GameState(WinCountBook& book);
  ~GameState();
  
  void pushMove(Move m);
  void popMove();

  int countOccurrence() const { return counter.countOccurrence(state.getHash()); }
  const HashEffectState& getState() const { return state; }
  const OpeningBookTracer& getTracer() const { return tracer; }
  int ply() const { return moves / 2 + 1; }

  Move bestMoveInBook() const
  {
    if (! tracer.isOutOfBook())
      return tracer.selectMove(state.getTurn(), false, true);
    return MOVE_INVALID;
  }
};

GameState::GameState(WinCountBook& book) 
  : state(SimpleState(HIRATE)), tracer(book), moves(0)
{
}

GameState::~GameState()
{
}

void GameState::pushMove(Move m)
{
  ++moves;
  hashStack.push(state.getHash());
  counter.addOccurrence(state.getHash());
  moveStack.push(state, m);
  bookStack.push(tracer.getStateIndex());
  if (! tracer.isOutOfBook())
    tracer.update(m);
}

void GameState::popMove()
{
  --moves;
  hashStack.pop();
  counter.removeOccurrence(state.getHash());
  moveStack.pop();
  tracer.setStateIndex(bookStack.top());
  bookStack.pop();
}

class CsaLogger
{
  std::ostream& output;
public:
  explicit CsaLogger(std::ostream& os)
    : output(os)
  {
  }
  ~CsaLogger() {}

  void init(const std::string& blackName, const std::string& whiteName,
	    const SimpleState& state)
  {
    output << "N+" << blackName << std::endl
	   << "N-" << whiteName << std::endl;
    output << state;
  }
  void pushMove(Move move, long thinkTime)
  {
    csaShow(output, move);
    output << std::endl << "T" << thinkTime << std::endl;
  }
  void writeLine(const char *line)
  {
    output << line << std::endl;
  }
  void writeComment(const std::string& comment)
  {
    output << "'" << comment << std::endl;
  }
};

class GamePlayer
{
  GameState& state;
  CArray<bool,2> computerPlayer;
  CsaLogger& logger;
  CsaTime csaTime;
public:
  GamePlayer(GameState& s, CsaLogger& l)
    : state(s), logger(l), csaTime(1500)  /** default: 25 min  */
  {
  }
  void setComputerPlayer(bool black, bool white);
  bool isComputer(Player turn) const
  {
    return computerPlayer[playerToIndex(turn)];
  }
  void run()
  {
    std::cerr << isComputer(BLACK) << " " << isComputer(WHITE) << "\n";
    while (1)
    {
      while (! isComputer(state.getState().getTurn()))
      {
	readAndProcessCommand();
      }
      makeMyMove();
    }
  }
private:
  void readAndProcessCommand();
  void makeMyMove();
  void doMyMove(Move bestMove);
};

void GamePlayer::setComputerPlayer(bool black, bool white)
{
  computerPlayer[playerToIndex(BLACK)] = black;
  computerPlayer[playerToIndex(WHITE)] = white;
}

void GamePlayer::readAndProcessCommand()
{
  std::string line;
  std::getline(std::cin, line);
  const long opThinkTime = csaTime.makeOpMove();
  if (line == "%TORYO")		// TODO
  {
    std::cerr << "勝ちました" << std::endl;
    throw NormalEndOfGame();
  }
  if (line == "undo")
  {
    state.popMove();
    logger.writeLine("%MATTA");	// csa の%MATTA は2手戻すので意味が違う?
    return;
  }
  if (line == "force")
  {
    setComputerPlayer(false, false);
    logger.writeLine("%CHUDAN");
    return;
  }
  if ((line == "black") || (line == "white"))
  {
    setComputerPlayer(line == "black", line == "white");
    return;
  }
  
  if (line.size() < 4)
    goto ignore;
  if (isdigit(line[0]) || line[1] == '*') // FIXME
  {
    std::cerr << line 
	      << "\nOp used:\t" << opThinkTime << std::endl;
    const Move opMove=psn::strToMove(line, state.getState());
    if (! state.getState().isValidMove(opMove, true))
    {
      std::cerr << "Illegal move " << std::endl;
      return;
    }
    logger.pushMove(opMove, opThinkTime);
    state.pushMove(opMove);
    if (state.countOccurrence() == 4)
    {
      std::cout << "%SENNICHITE" << std::endl; // TODO
      logger.writeLine("%SENNICHITE");
      std::cerr << "千日手" << std::endl;
      throw NormalEndOfGame();
    }
    return;
  }
ignore:
  std::cerr << "ignored line " << line << "\n";
  logger.writeComment("ignored line " + line);
}


void GamePlayer::doMyMove(Move bestMove)
{
  if ((bestMove == MOVE_INVALID)
      || (! state.getState().isValidMove(bestMove, true)))
  {
    std::cout << ((alt(state.getState().getTurn()) == BLACK) ? "Black" : "White")
	      << " mates!\n";
    logger.writeLine("%TORYO");
    return;
  }

  std::cerr << "Chose:\t" << psn::show(bestMove) << std::endl;
  const int ply = state.ply();
  const long myThinkTime = csaTime.makeMyMove();
  std::cout << ply << ". ... " << psn::show(bestMove)
	    << "  " << csaTime.getMyLeft() << std::endl << std::flush;

  logger.pushMove(bestMove, myThinkTime);
  state.pushMove(bestMove);
  std::cerr << "Used:\t" << myThinkTime << std::endl;
  std::cerr << "Time Left:\t" << csaTime.getMyLeft() << std::endl;
}

void GamePlayer::makeMyMove()
{
  /** Start with openning book database */
  if (usedatabase)
  {
    const Move bestMove = state.bestMoveInBook();
    if (bestMove)
    {
      doMyMove(bestMove);
      return;
    }
  }
  
  /** Out of openning book */
#if 0
  // 後でクラスにいれる
  HashKey myLastMoveStateHash;
  bool myLastMoveThreatKing = false;
#endif

      SimpleHashTable table(10000000,50);
#if 0
    {
      //sennnichite
      const Player turn = state.getState().getTurn();
      assert(turn == (issente ? BLACK : WHITE));
      if (checkOccurence(state) == 3)
      {
	if (myLastMoveThreatKing)
	{
	  /** 王手つきの千日手 */
	  SimpleHashRecord *record = table.allocate(myLastMoveStateHash,limit);
	  record->setUpperBound(turn, limit, MoveLogProb(MOVE_INVALID, 100),
				mtdf_t::winValue(turn));
	}
      }
#endif
      CountRecorder recorder;
      mtdf_t mtdfSearcher(state_t(state.getState()),table,recorder);
      
      Move bestMove =
	mtdfSearcher.computeBestMoveIteratively(limit,/*opMove*/
						MOVE_INVALID,200,600,searchNodeLimit,
						RealTime(5));
      doMyMove(bestMove);
#if 0
      myLastMoveThreatKing = 
	EffectUtil::isKingInCheck(state.getTurn(), state);
      myLastMoveStateHash = state.getHash();
#endif
}


void play(int argc,char **argv) 
{
  /** Set output csa file */
  myname="GPSSHOGI";
  opname="HUMAN";

  csa_output="gpsshogi.csa";
  CsaTime csaTime(1500);		// TODO
  std::string output_filename = opname+csaTime.getStart()+csa_output;
  std::ofstream output(output_filename.c_str());

  const std::string& blackName = (issente ? myname : opname);
  const std::string& whiteName = (issente ? opname : myname);

  CsaLogger logger(output);
  SimpleState sstate;		// TODO
  logger.init(blackName, whiteName, sstate);
  
  std::string bookfilename = OSL_DATADIR;
  bookfilename += "joseki.dat";
  WinCountBook book(bookfilename.c_str());

  GameState state(book);
  GamePlayer player(state, logger);
  player.setComputerPlayer(issente, ! issente);
#ifdef USE_COMPOSIT_EVAL
  piecePairEvalTable.loadFromBinaryFile(pairTableFilename.c_str());
#endif
  
  /** Ready */
  player.run();
}


int main(int argc, char **argv)
{
  std::cout << "gpsshogi (compatible with GNU Shogi)\n" << std::flush;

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
