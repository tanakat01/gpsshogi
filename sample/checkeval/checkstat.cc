/**
 * @file
 * 評価関数の成績確認用.
 * osl/sample/checkstat とほぼ同じコードだが，
 * PieceCost を使わない点と， h_estimator を色々選べる点が違う
 * また dominance は必ず使う
 */
#include "osl/checkmate/dualCheckMateSearcher.h"
#include "osl/checkmate/dualCheckMateSearcher.tcc"
#include "osl/checkmate/checkmateSearcher.tcc"

#include "osl/checkmate/analyzer/checkTableAnalyzer.h"
#include "osl/checkmate/simpleCheckHashTable.h"
#include "osl/checkmate/dominanceTable.h"
#include "osl/checkmate/checkHashRecord.h"
#include "osl/checkmate/checkMateRecorder.h"
#include "osl/checkmate/h_estimator/attackStand.h"
#include "osl/checkmate/h_estimator/weightedLiberty.h"
#include "osl/checkmate/h_estimator/functions.h"
#include "osl/checkmate/h_estimator/slowEval.h"
#include "osl/checkmate/h_estimator/kingPosition.h"
#include "osl/checkmate/h_estimator/discriminant.h"
#include "osl/checkmate/libertyEstimator.h"
#include "osl/checkmate/nullEstimator.h"
#include "osl/checkmate/nullCost.h"
#include "osl/record/csaString.h"
#include "osl/record/csa.h"
#include "osl/hashEffectState.h"
#include "osl/perfmon.h"

#include <boost/scoped_ptr.hpp>
#include <string>
#include <iostream>
#include <fstream>
#include <cstdlib>
#include <unistd.h>

using namespace osl;
using namespace osl::checkmate;
using namespace osl::checkmate::h_estimator;
using record::ICsaRecordStream;
void usage(const char *prog)
{
  using namespace std;
  cerr << "Usage: " << prog << " [-vpEOt] [-H heuristic-type] "
       << "[-w proof-weightfilename] [-W disproof-weightfilename] "
       << "[-C optimicity=1]"
       << "[-P limit-pair-tolerance=1024]"
       << "[-T tree-size-out] [-F FILES] "
       << "[-l nodelimit] [-L loglimit] [-o tree-output-filename] "
       << "[-d logdepth] [-A depth(>0)] [-a depth(>0)] csa-filenames "
       << endl
       << "-v show result\n"
       << "-p show proof tree\n"
       << "-A depth  show all tree (expanding solved branch)\n"
       << "-a depth  show tree\n"
       << "-E show filnames that are solved and found to be 'escape'\n"
       << "-t force turn's player to attack even if he is in check\n"
       << "-O use outline format for dumping tree\n"
       << endl;
  exit(1);
}

bool verbose=false;
unsigned long long totalCycles=0;
size_t limit = 409600; // 3900;
bool showProofTree = false;
int showAllTreeDepth = 0;
int showTreeDepth = 0;
bool showEscapeFilename = false;
bool forceAttack = false;
int numCheckMate=0, numEscape=0, numUnkown=0;
bool useOutlineFormat = false;
size_t logThreshold = 0;
std::string heuristicsType;
const char *proofWeightsFilename = 0;
const char *disproofWeightsFilename = 0;

std::ostream *treeOut = 0;
std::ostream *treeSizeOut = 0;
double sumTreeSize = 0.0;
double sumNodes = 0.0;
unsigned int optimicity = 1;	// TODO: 英語
unsigned int tolerance = 1024;
bool discriminantMode = false;
unsigned int discriminantProofRange = 16;
unsigned int discriminantDisproofRange = 32;
unsigned int libertyMode = 0;

void searchFile(const char *filename);

int main(int argc, char **argv)
{
  const char *program_name = argv[0];
  bool error_flag = false;
  extern char *optarg;
  extern int optind;

  const char *FILES = 0;
  treeOut = &std::cout;
  boost::scoped_ptr<std::ofstream> treefs, treesizefs;
    
  char c;
  while ((c = getopt(argc, argv, "A:a:C:d:D:H:F:EL:l:Oo:T:P:pR:r:tw:W:vh")) != EOF)
  {
    switch(c)
    {
    case 'A':	showAllTreeDepth = atoi(optarg);
      assert(showAllTreeDepth);
      break;
    case 'a':	showTreeDepth = atoi(optarg);
      assert(showTreeDepth);
      break;
    case 'C':	optimicity = atoi(optarg);
      assert(optimicity);
      break;
    case 'D':	discriminantMode = true;
      switch (optarg[0])
      {
      case 'A': libertyMode = discriminant::ASSIGN;
	break;
      case 'S': libertyMode = discriminant::SUBSTITUTE;
	break;
      case 'M': libertyMode = discriminant::MAX;
	break;
      default:
	;
      }
      break;
    case 'd':	checkmate::CheckMateRecorder::DepthTracer::maxVerboseLogDepth 
							     = atoi(optarg);
      break;
    case 'E':	showEscapeFilename = true;
      break;
    case 'F':	FILES = optarg;
      break;
    case 'H':	heuristicsType = optarg;
      break;
    case 'L':	logThreshold = atoi(optarg);
      assert(logThreshold);
      break;
    case 'l':	limit = atoi(optarg);
      assert(limit);
      break;
    case 'O':	useOutlineFormat = true;
      break;
    case 'o':	treefs.reset(new std::ofstream(optarg));
      treeOut = &*treefs;
      break;
    case 'p':	showProofTree = true;
      break;
    case 'P':	tolerance = atoi(optarg);
      assert(tolerance);
      break;
    case 'r':	discriminantProofRange = atoi(optarg);
      assert(discriminantProofRange);
      break;
    case 'R':	discriminantDisproofRange = atoi(optarg);
      assert(discriminantDisproofRange);
      break;
    case 't':	forceAttack = true;
      break;
    case 'T':	treesizefs.reset(new std::ofstream(optarg));
      treeSizeOut = &*treesizefs;
      break;
    case 'v':	verbose = true;
      break;
    case 'w':	proofWeightsFilename = optarg;
      break;
    case 'W':	disproofWeightsFilename = optarg;
      break;
    default:	error_flag = true;
    }
  }
  argc -= optind;
  argv += optind;

  if (error_flag || ((argc < 1) && (! FILES)))
    usage(program_name);

  std::cerr << "limit " << limit << "\n";
  try
  {
    for (int i=0; i<argc; ++i)
    {
      searchFile(argv[i]);
      totalCycles = 0;
    }
    if (FILES)
    {
      std::ifstream is(FILES);
      assert(is);
      std::string filename;
      size_t count=0;
      while (is >> filename)
      {
	if (treeSizeOut && (++count % 512) == 0)
	{
	  std::cerr << sumTreeSize / sumNodes << "\n";
	  *treeSizeOut << std::flush;
	}
	searchFile(filename.c_str());
	totalCycles = 0;
      }
    }
    std::cerr << "check " << numCheckMate << " escape " << numEscape
	      << " unknown " << numUnkown << "\n";
    if (treeSizeOut)
    {
      std::cerr << "tree ratio " << sumTreeSize << " / " 
		<< sumNodes << " = " << sumTreeSize / sumNodes << "\n";
      std::cerr << "tree ratio " << (unsigned long long)sumTreeSize << " / " 
		<< (unsigned long long)sumNodes 
		<< " = " << sumTreeSize / sumNodes << "\n";
    }
  }
  catch (std::exception& e)
  {
    std::cerr << e.what() << "\n";
    return 1;
  }
}

void dumpTree(const CheckTableAnalyzer& analyzer,
	      const CheckHashRecord *record)
{
  if (showAllTreeDepth)
  {
    analyzer.showTree(record,*treeOut,showAllTreeDepth,true,false,logThreshold);
  }
  if (showTreeDepth)
  {
    analyzer.showTree(record,*treeOut,showTreeDepth,false,false,logThreshold);
  }
}

template <class Eval>
void search(const char *filename);

// TODO: 評価関数の読み込みは1回で充分
template <class PrimitiveEval>
void readEvalAndSearch(const char *filename,
		       bool inverse, bool pow2)
{
  Intercept<PrimitiveEval>::proof = 0.0;
  Intercept<PrimitiveEval>::disproof = 0.0;
  
  if (proofWeightsFilename)
  {
    std::ifstream isp(proofWeightsFilename);
    isp >> Intercept<PrimitiveEval>::proof;
    PrimitiveEval::readProof(isp);
    assert(isp);
    double dummy;
    if (isp >> dummy)
    {
      std::cerr << "additional data found in proof weights\n"
		<< dummy << "\n";
      exit(1);
    }
  }
  if (disproofWeightsFilename)
  {
    std::ifstream isd(disproofWeightsFilename);
    isd >> Intercept<PrimitiveEval>::disproof;
    PrimitiveEval::readDisproof(isd);
    assert(isd);
    double dummy;
    if (isd >> dummy)
    {
      std::cerr << "additional data found in disproof weights\n"
		<< dummy << "\n";
      exit(1);
    }
  }
  if (inverse && pow2)
  {
    search<Inverse<Pow2<Intercept<PrimitiveEval> > > >(filename);
  }
  else if (inverse)
  {
    search<Inverse<Intercept<PrimitiveEval> > >(filename);
  }
  else if (pow2)
  {
    search<Pow2<Intercept<PrimitiveEval> > >(filename);
  }
  else
  {
    search<Intercept<PrimitiveEval> >(filename);
  }
}

// TODO: 評価関数の読み込みは1回で充分
template <class PrimitiveEval>
void readDiscriminantAndSearch(const char *filename,
			       bool logInv2Inv)
{
  using namespace osl::checkmate::discriminant;
  typedef discriminant::Intercept<PrimitiveEval> intercept_t;
  intercept_t::intercept = 0.0;
  
  assert(proofWeightsFilename);	// 流用
  {
    std::ifstream isp(proofWeightsFilename);
    isp >> discriminant::Intercept<PrimitiveEval>::intercept;
    PrimitiveEval::readText(isp);
    assert(isp);
    double dummy;
    if (isp >> dummy)
    {
      std::cerr << "additional data found in discriminant weights\n"
		<< dummy << "\n";
      exit(1);
    }
  }
  assert(! disproofWeightsFilename);
  if (logInv2Inv)
  {
    typedef MapDiscriminant<LogInv2Inv<intercept_t> > discriminant_t;
    discriminant_t::proofRange    = discriminantProofRange;
    discriminant_t::disproofRange = discriminantDisproofRange;
    discriminant_t::libertyMode   = libertyMode;
    search<Unsigned2Double<discriminant_t> >(filename);
  }
  else
  {
    typedef MapDiscriminant<intercept_t> discriminant_t;
    discriminant_t::proofRange    = discriminantProofRange;
    discriminant_t::disproofRange = discriminantDisproofRange;
    discriminant_t::libertyMode   = libertyMode;
    search<Unsigned2Double<discriminant_t> >(filename);
  }
}


void searchFile(const char *filename)
{
  if (verbose)
    std::cerr << "\nsolving " << filename << "\n";
  if (! heuristicsType.empty())
  {
    assert(proofWeightsFilename || disproofWeightsFilename);
    if (heuristicsType[0] == 'a')
    {
      bool inverse = false;
      bool pow2 = false;
      if ((heuristicsType == "aml") || (heuristicsType == "am"))
	inverse = true;
      if ((heuristicsType == "aml") || (heuristicsType == "al"))
	pow2 = true;
      if (discriminantMode)
	readDiscriminantAndSearch<discriminant::AttackStand>(filename, pow2);
      else
	readEvalAndSearch<AttackStand>(filename, inverse, pow2);
    }
    else if (heuristicsType[0] == 'A')
    {
      bool inverse = false;
      bool pow2 = false;
      if ((heuristicsType == "Aml") || (heuristicsType == "Am"))
	inverse = true;
      if ((heuristicsType == "Aml") || (heuristicsType == "Al"))
	pow2 = true;
      if (discriminantMode)
	readDiscriminantAndSearch<discriminant::AttackStandFirstPieceImportance>
	  (filename, pow2);
      else
	readEvalAndSearch<AttackStandFirstPieceImportance>
	  (filename, inverse, pow2);
    }
    else if (heuristicsType[0] == 'e')
    {
      bool inverse = false;
      bool pow2 = false;
      if ((heuristicsType == "eml") || (heuristicsType == "em"))
	inverse = true;
      if ((heuristicsType == "eml") || (heuristicsType == "el"))
	pow2 = true;
      if (discriminantMode)
      {
	typedef discriminant::Sum<discriminant::AttackStandFirstPieceImportance,
	  discriminant::WeightedLiberty3x3> eval_t;
	readDiscriminantAndSearch<eval_t>(filename, pow2);
      }
      else
      {
	typedef Sum<AttackStandFirstPieceImportance,WeightedLiberty3x3>
	  eval_t;
	readEvalAndSearch<eval_t>(filename, inverse, pow2);
      }
    }
    else if (heuristicsType[0] == 'k')
    {
      bool inverse = false;
      bool pow2 = false;
      if ((heuristicsType == "kml") || (heuristicsType == "km"))
	inverse = true;
      if ((heuristicsType == "kml") || (heuristicsType == "kl"))
	pow2 = true;
      if (discriminantMode)
      {
	typedef discriminant::Sum<discriminant::AttackStandFirstPieceImportance,
	  discriminant::Sum<discriminant::WeightedLiberty3x3,
	  discriminant::KingPosition> > eval_t;
	readDiscriminantAndSearch<eval_t>(filename, pow2);
      }
      else
      {
	typedef Sum<AttackStandFirstPieceImportance,
	  Sum<WeightedLiberty3x3, KingPosition> >
	  eval_t;
	readEvalAndSearch<eval_t>(filename, inverse, pow2);
      }
    }
    else if (heuristicsType[0] == 'C')
    {
      bool inverse = false;
      bool pow2 = false;
      if ((heuristicsType == "Cml") || (heuristicsType == "Cm"))
	inverse = true;
      if ((heuristicsType == "Cml") || (heuristicsType == "Cl"))
	pow2 = true;
      if (discriminantMode)
      {
	typedef discriminant::Sum<discriminant::AttackStandFirstPieceImportance,
	  discriminant::Sum<discriminant::WeightedLiberty3x3,
	  discriminant::Sum<discriminant::KingPosition, 
	  discriminant::PtypeO3x3> > > eval_t;
	readDiscriminantAndSearch<eval_t>(filename, pow2);
      }
      else
      {
	typedef Sum<AttackStandFirstPieceImportance,
	  Sum<WeightedLiberty3x3, Sum<KingPosition, PtypeO3x3> > >
	  eval_t;
	readEvalAndSearch<eval_t>(filename, inverse, pow2);
      }
    }
    else
    {
      assert("unknown heuristics type" == 0);
    }
  }
  else
  {
    // search<Unsigned2Double<PureLibertyEstimator> >(filename);
    search<Unsigned2Double<NullEstimator> >(filename);
  }
}

/**
 * CSA 形式のファイルから stream から1局面(だけを)読む
 */
void readCsaState(std::istream& is, SimpleState& state)
{
  record::Record rec;
  record::ICsaRecordStream irs(is);
  irs.load(&rec);
  state = rec.getInitialState();
}


template <Player P, class Searcher>
void testWinOrLose(const char *curFilename,
		   Searcher& searcher,
		   const SimpleState& sstate, int limit)
{
  typedef typename Searcher::table_t table_t;
  HashEffectState state((NumEffectState(sstate)));
  const PathEncoding path(state.getTurn());
  if ((! forceAttack) 
      && state.hasEffectBy(alt(P),state.template getKingPosition<P>()))
  {
    // 相手から王手がかかっている
    clock_start();
    const bool lose = searcher.template isLosingState<P>(limit, state, path);
    totalCycles += clock_stop();
#if 0
    std::cerr << " done\n";
#endif
    if (verbose)
    {
      const table_t& table = searcher.getTable(alt(P));
      const CheckHashRecord *record = table.find(state.getHash());
      CheckTableAnalyzer analyzer(useOutlineFormat);
      dumpTree(analyzer, record);
      if (lose)
      {
	++numCheckMate;
	const size_t treeSize = analyzer.proofTreeSize(record,path,false);
	std::cerr << "lose\n";
	std::cerr << "proof tree " << treeSize << "\n";
	if (treeSizeOut)
	{
	  sumTreeSize += treeSize;
	  sumNodes += table.size();
	  *treeSizeOut << treeSize << " " << table.size() << "\n";
	}
	if (showProofTree)
	  analyzer.showProofTree(record,path,false,*treeOut);
	return;
      }
      else
      {
	assert(record);
	if (showEscapeFilename)
	  std::cerr << curFilename << "\n";
	if (isCheckmateFail(record->proofDisProof)
	    || record->findLoop(path))
	{
	  ++numEscape;
	  const size_t treeSize = analyzer.disproofTreeSize(record,path,true);
	  std::cerr << "escape\n";
	  std::cerr << "disproof tree " << treeSize << "\n";
	  if (treeSizeOut)
	  {
	    sumTreeSize += treeSize;
	    sumNodes += table.size();
	    *treeSizeOut << treeSize << " " << table.size() << "\n";
	  }

	  if (showProofTree)
	    analyzer.showProofTree(record,path,true,*treeOut);
	  return;
	}
	else
	{
	  assert(! isFinal(record->proofDisProof));
	  ++numUnkown;
	  std::cerr << "unknown " << record->proofDisProof << "\n";
	  return;
	}
      }
    }
  }
  else
  {
    Move checkMateMove;
    clock_start();
    const bool win = searcher.
      template isWinningState<P>(limit, state, path, checkMateMove);
    totalCycles += clock_stop();
#if 0
    std::cerr << " done\n";
#endif
    if (verbose)
    {
      const table_t& table = searcher.getTable(P);
      const CheckHashRecord *record = table.find(state.getHash());
      CheckTableAnalyzer analyzer(useOutlineFormat);
      if ((record->proofDisProof != CheckMate)
	  && (record->proofDisProof != NoCheckMate))
	std::cerr << record->proofDisProof << "\n";
      // std::cerr << record->bestResultInSolved << "\n";
      dumpTree(analyzer, record);
      if (win)
      {
	++numCheckMate;
	const size_t treeSize = analyzer.proofTreeSize(record,path,true);
	std::cerr << "win by " << checkMateMove << "\n";
	std::cerr << "proof tree " << treeSize << "\n";
	if (treeSizeOut)
	{
	  sumTreeSize += treeSize;
	  sumNodes += table.size();	  
	  *treeSizeOut << treeSize << " " << table.size() << "\n";
	}
	if (showProofTree)
	  analyzer.showProofTree(record,path,true,*treeOut);
	return;
      }
      else
      {
	assert(record);
	if (isFinal(record->proofDisProof)
	    || record->findLoop(path))
	{
	  ++numEscape;
	  const size_t treeSize = analyzer.disproofTreeSize(record,path,false);
	  std::cerr << "no checkmate\n";
	  std::cerr << "disproof tree " << treeSize << "\n";
	  if (treeSizeOut)
	  {
	    sumTreeSize += treeSize;
	    sumNodes += table.size();	    
	    *treeSizeOut << treeSize << " " << table.size() << "\n";
	  }
	  if (showProofTree)
	    analyzer.showProofTree(record,path,false,*treeOut);
	  return;
	}
	else
	{
	  ++numUnkown;
	  std::cerr << "unknown " << record->proofDisProof << "\n";
	  return;
	}
      }
    }
  }
}

template <class Eval>
void search(const char *filename)
{
  Truncate<Eval>::divide = optimicity;
  LimitPair<Truncate<Eval> >::tolerance = tolerance;
  SlowEval::eval.reset(new Wrapper<LimitPair<Truncate<Eval> > >());

  std::ifstream is(filename);
  typedef DualCheckMateSearcher<HashEffectState, DominanceTable, 
    SlowEval, NullCost> searcher_t;
  searcher_t searcher(20000000, verbose);

  SimpleState state;
  readCsaState(is, state);

  if (state.getTurn() == BLACK)
    testWinOrLose<BLACK,searcher_t>(filename, searcher, state, limit);
  else
    testWinOrLose<WHITE,searcher_t>(filename, searcher, state, limit);


  clock_message(totalCycles, "total ", 
		searcher.searcher(BLACK).getTotalNodeCount()
		+ searcher.searcher(WHITE).getTotalNodeCount());
  clock_message(totalCycles, "unique", 
		searcher.getTable(BLACK).size()
		+ searcher.getTable(WHITE).size());
}


/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
