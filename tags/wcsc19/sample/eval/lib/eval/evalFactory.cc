#include "eval/evalFactory.h"

#include "eval/eval.h"
#include "eval/progress.h"
#include "eval/progressFeature.h"
#include "eval/openMidEnding.h"
#include "eval/openMid2Ending.h"
#include "osl/eval/experimental/testEval.h"

gpsshogi::Eval *
gpsshogi::EvalFactory::newEval(const std::string &name)
{
  if (name == "piece") {
    return new gpsshogi::PieceEval();
  }
  else if (name == "rich0") {
    return new gpsshogi::RichEval(0);
  }
  else if (name == "rich1") {
    return new gpsshogi::RichEval(1);
  }
  else if (name == "frich0") {
    return new gpsshogi::RichEval(0, true);
  }
  else if (name == "frich1") {
    return new gpsshogi::RichEval(1, true);
  }
  else if (name == "frich2") {
    return new gpsshogi::RichEval(2, true);
  }
  else if (name == "prich0") {
    return new gpsshogi::ProgressRichEval(0);
  }
  else if (name == "prich1") {
    return new gpsshogi::ProgressRichEval(1);
  }
  else if (name == "prich2") {
    return new gpsshogi::ProgressRichEval(2);
  }
  else if (name == "kprich") {
    return new gpsshogi::KProgressRichEval(0);
  }
  else if (name == "kprich1") {
    return new gpsshogi::KProgressRichEval(1);
  }
  else if (name == "kprich2") {
    return new gpsshogi::KProgressRichEval(2);
  }
  else if (name == "progress") {
    return new gpsshogi::ProgressEval();
  }
  else if (name == "progresskingtable") {
    return new gpsshogi::ProgressKingTable();
  }
#if (defined LEARN_TEST_PROGRESS)
  else if (name == "handprogress") {
    return new gpsshogi::HandProgressFeatureEval();
  }
  else if (name == "effectprogress") {
    return new gpsshogi::EffectProgressFeatureEval();
  }
#endif
  else if (name == "yprogressprogress") {
    return new gpsshogi::YProgressProgress();
  }
  else if (name == "stabletesteval") {
    return new gpsshogi::StableTestEval();
  }
  else if (name == "openmidendingtest0") {
    return new gpsshogi::OpenMidEndingForTest(0);
  }
  else if (name == "openmidendingtest1") {
    return new gpsshogi::OpenMidEndingForTest(1);
  }
  else if (name == "kopenmidending") {
    return new gpsshogi::KOpenMidEnding();
  }
  else if (name == "stableopenmidending") {
    return new gpsshogi::StableOpenMidEnding();
  }
  else if (name == "kopenmid2ending") {
    return new gpsshogi::KOpenMid2Ending();
  }
  else if (name == "stableopenmid2ending") {
    return new gpsshogi::StableOpenMid2Ending();
  }
  return NULL;
}
