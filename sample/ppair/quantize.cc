// quantize.cc

#include "osl/compositEval.h"
#include "osl/stat/histogram.h"
#include <boost/scoped_array.hpp>
#include <iostream>
#include <cstdlib>
#include <cstdio>
#include <unistd.h>

void usage(const char *prog)
{
  using namespace std;
  cerr << "Usage: " << prog << " -o output -w weights -s scaling"
       << endl;
  exit(1);
}

using namespace osl;

int main(int argc, char **argv)
{
  nice(20);

  const char *program_name = argv[0];
  bool error_flag = false;
  extern char *optarg;
  extern int optind;
  char c;

  const char *weightsFileName = 0;
  const char *outputFileName = 0;
  size_t scaling = 4096 * 4;
  while ((c = getopt(argc, argv, "o:s:w:vh")) != EOF)
  {
    switch(c)
    {
    case 'o':   outputFileName = optarg;
      break;
    case 'w':   weightsFileName = optarg;
      break;
    case 's':   scaling = atoi(optarg);
      break;
    default:	error_flag = true;
    }
  }
  argc -= optind;
  argv += optind;
  if (error_flag || (! outputFileName) || (! weightsFileName))
    usage(program_name);

  std::cerr << "start reading\n";

  boost::scoped_array<double> 
    weights(new double[PiecePairEvalTable::maxPairIndex]);
  {
    FILE *fp = fopen(weightsFileName, "r");
    assert(fp);
    for (size_t i=0; i<PiecePairEvalTable::maxPairIndex; ++i)
      fscanf(fp, "%lf", &weights[i]);
    fclose(fp);
  }

  std::cerr << "start conversion\n";

  boost::scoped_array<signed char>
    output(new signed char[PiecePairEvalTable::maxPairIndex]);
  std::fill(&output[0], &output[0]+PiecePairEvalTable::maxPairIndex,
	    static_cast<signed char>(0));
  output[0] = 0;
  size_t numOutOfRanges = 0;
  stat::Histogram histogram(1,256); // [0,255]
  for (size_t i=1; i<PiecePairEvalTable::maxPairIndex; ++i)
  {
    if (! weights[i])
      continue;
    int result = static_cast<int>(weights[i] * scaling);
    if (result < -127)
    {
      ++numOutOfRanges;
      result = -127;
    }
    else if (result > 127)
    {
      ++numOutOfRanges;
      result = 127;
    }
    output[i] = static_cast<signed char>(result);
    histogram.add(output[i]+127);
    if (output[i])
    {
      unsigned int i1, i2;
      PiecePairEvalTable::meltIndex(i, i1, i2);
      if (i1 != i2)
      {
	const unsigned int alternative
	  = ((i != PiecePairEvalTable::indexOf(i1,i2))
	     ? PiecePairEvalTable::indexOf(i1,i2)
	     : PiecePairEvalTable::indexOf(i2,i1));
	assert(i != alternative);
	assert(output[alternative] == 0);
	output[alternative] = output[i];
      }
    }
  }

  std::cerr << "#out of range = " << numOutOfRanges << "\n";
  histogram.show(std::cerr);
  
  std::cerr << "start writing\n";
  FILE *fp = fopen(outputFileName, "w");
  assert(fp);
  const size_t written = fwrite(&output[0], sizeof(output[0]), 
				PiecePairEvalTable::maxPairIndex, fp);
  assert(written == PiecePairEvalTable::maxPairIndex);
  fclose(fp);
  return 0;
}


/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
