/*
 * show_progress
 */

#include "osl/record/record.h"
#include "osl/record/csa.h"
#include "osl/record/kisen.h"
#include "osl/stat/ratio.h"
#include "osl/stat/histogram.h"
#include "osl/stat/variance.h"
#include "osl/simpleState.h"
#include "osl/progress.h"
#include "osl/applyMove.h"

#include <iostream>
#include <cstdlib>
#include <unistd.h>

using namespace osl;

void usage(const char *prog)
{
  using namespace std;
  cerr << "Usage: " << prog << " [-N atmost-N-games] [-k kisenFileName] csa-filenames "
       << endl;
  // kisenファイル と csaファイル を再生
  exit(1);
}

class ProgressAnazyzer
{
  stat::Ratio ratio01;
  stat::Ratio ratio05;
  stat::Ratio ratio10;
  stat::Ratio ratio20;
  stat::Histogram last_val, last_moves;
  stat::Variance last_val_var, last_moves_var;
public:
  ProgressAnazyzer()
    : ratio01("progress01"),
      ratio05("progress05"),
      ratio10("progress10"),
      ratio20("progress20"),
      last_val(20,15,100), last_moves(20,10,50)
  {
  }
  ~ProgressAnazyzer()
  {
    std::cout << "progress " << last_val_var.getAverage() 
	      << " " << last_val_var.variance() << "\n";
    last_val.show(std::cout);
    std::cout << "moves " << last_moves_var.getAverage() 
	      << " " << last_moves_var.variance() << "\n";
    last_moves.show(std::cout);
  }
  void processKifu(osl::vector<Move> const& moves)
  {
    SimpleState state(HIRATE);
    Progress progress(state);
    for (size_t i=0; i<moves.size(); ++i)
    {
      const int prev = progress.getVal();
      ApplyMoveOfTurn::doMove(progress, state, moves[i]);
      state.doMove(moves[i]);
      const int cur = progress.getVal();
      // std::cout << i << " " << cur << "\n";
      ratio01.add(cur > prev);
      ratio05.add((cur+5) > prev);
      ratio10.add((cur+10) > prev);
      ratio20.add((cur+20) > prev);
    }
    last_val.add(progress.getVal());
    last_val_var.add(progress.getVal());
    last_moves.add(moves.size());
    last_moves_var.add(moves.size());
  }
};

int main(int argc, char **argv)
{
  const char *program_name = argv[0];
  bool error_flag = false;
  bool verbose;
  const char *kisenFilename = 0;
  
  extern char *optarg;
  extern int optind;
  char c;
  size_t num_records = 1;
  while ((c = getopt(argc, argv, "N:k:vh")) != EOF)
    {
      switch(c)
	{
	case 'k': kisenFilename = optarg;
	  break;
	case 'N': num_records = atoi(optarg);
	  break;
	case 'v': verbose = true;
	  break;
	default:	error_flag = true;
	}
    }
  argc -= optind;
  argv += optind;

  if (error_flag)
    usage(program_name);

  try
    {
      nice(20);
      size_t record_processed = 0;

      ProgressAnazyzer analyzer;
      
      //最初は Kisenファイルを処理
      if (kisenFilename)
	{
	  KisenFile kisenFile(kisenFilename);
	  
	  for (size_t i=0; i<kisenFile.size(); i++)
	    {
	      if (++record_processed > num_records)
		break;
	      const vector<Move> moves=kisenFile.getMoves(i);
	      analyzer.processKifu (moves);
	    }
	}

      //次に CSAファイルを処理
      for (int i=0; i<argc; ++i)
	{
	  if (++record_processed > num_records)
	    break;
	  CsaFile file(argv [i]);
	  const vector<Move> moves=file.getRecord().getMoves();

	  analyzer.processKifu (moves);
	}
    }

  catch (std::exception& e)
    {
      std::cerr << e.what() << "\n";
      return 1;
    }
}

// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
