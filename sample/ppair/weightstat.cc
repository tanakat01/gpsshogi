// weightstat.cc
// 作りかけの重み評価コード
#include "osl/kisen.h"
#include "osl/numEffectState.h"
#include "osl/piecePairEval.h"
#include "osl/effectUtil.h"
#include "osl/moveVector.h"
#include "osl/pieceEval.h"
#include <valarray>
#include <cstdlib>
#include <cstdio>
#include <unistd.h>

void usage(const char *prog)
{
  using namespace std;
  cerr << "Usage: " << prog << " [-N#games] -a occurrence-filename"
       << " [-WI] [-m min] [-M max] [-T threshold=20] "
       << " [-o weights filename] [-t tmp weights filename] \n"
       << " -W weighted siblings\n"
       << " -I ignore siblings\n"
       << endl;
  exit(1);
}


using namespace osl;
using namespace osl::ppair;

int progressMin = 0;
int progressMax = 10000;
const char *input_filename = "weights.txt";

typedef NumEffectState state_t;

KisenFile kisenFile("../../nodist/data/kisen/01.kif");
size_t maxGames = 0;

int main(int argc, char **argv)
{
  nice(20);

  const char *program_name = argv[0];
  bool error_flag = false;
  extern char *optarg;
  extern int optind;
  char c;

  const char *activityFileName = 0;
  size_t threshold=20;
  while ((c = getopt(argc, argv, "a:IN:m:M:T:t:o:Wvh")) != EOF)
  {
    switch(c)
    {
    case 'I':   policy = SiblingUtil::IGNORE;
      break;
    case 'N':   maxGames = atoi(optarg);
      break;
    case 'm':   progressMin = atoi(optarg);
      break;
    case 'M':   progressMax = atoi(optarg);
      break;
    case 'a':   activityFileName = optarg;
      break;
    case 'T':   threshold = atoi(optarg);
      break;
    case 't':   tmp_filename = optarg;
      break;
    case 'o':   input_filename = optarg;
      break;
    case 'W':   policy = SiblingUtil::DIVIDE;
      break;
    default:	error_flag = true;
    }
  }
  argc -= optind;
  argv += optind;
  if (error_flag || (! activityFileName))
    usage(program_name);

  if (! maxGames)
    maxGames = kisenFile.size();

  for (size_t i=0;i<maxGames;i++)
  {
    if (terminate)
      break;
      
    if(i==172518) 
      continue;
    if (i % 1000 == 0)
      std::cerr << "\nprocessing " << i << "-" << i+1000 << " th record\n";
    if ((i % 100) == 0) 
      std::cerr << '.';
    NumEffectState state(kisenFile.getInitialState());
    const std::vector<Move> moves=kisenFile.getMoves(i);
    DiscriminationInstanceArray& data = data_pool[count % data_pool_size];
    SiblingUtil::generateInstances(state, moves, activities, policy,
				   progressMin, progressMax, data);
    ++count;
    buf.send(&data);
  }

  return 0;
}


/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
