/* quiescenceGenerator.cc
 */
#include "osl/ppair/quiescenceGenerator.h"
#include "osl/ppair/captureAnnotations.h"
#include "osl/ppair/discriminationInstance.h"
#include "osl/ppair/pairDifference.h"
#include "osl/progress.h"
#include "osl/moveVector.h"
#include <fstream>
#include <iostream>
osl::ppair::QuiescenceGenerator::
QuiescenceGenerator(const Activity& a, SiblingPolicy p,
		    size_t numMatches, const char *annotationFilename,
		    bool ignore)
  : activities(a), policy(p), ignoreHotMove(ignore)
{
  annotations.reset(new CaptureAnnotations[numMatches]);
  std::ifstream is(annotationFilename);
  for (size_t i=0; i<numMatches; ++i)
  {
    annotations[i].loadFrom(is);
  }
  if (! is)
  {
    std::cerr << "cannot read " << annotationFilename << "\n";
  }
}

osl::ppair::QuiescenceGenerator::
~QuiescenceGenerator()
{
}

void osl::ppair::QuiescenceGenerator::
generate(size_t matchID,
	 NumEffectState& state, size_t positionID, 
	 const std::vector<Move>& moves,
	 DiscriminationInstanceArray& out)
{
  // FIXME: 0番目が PiecePairEvalTable で使われないことに依存
  const size_t PieceEvalIndex = 0;
  out.clear();

  const CaptureAnnotations& annotation = annotations[matchID];

  Progress progress(state);
  MoveVector siblings;
  for (size_t j=0;j<moves.size();j++)
  {
    const Move nextMove = moves[j];
    siblings.clear();
    const int pieceVal = annotation.getAnnotation(j);
    if (pieceVal == CaptureAnnotations::winValue)
      return;
    if (pieceVal == -CaptureAnnotations::winValue)
      return;

    if (ignoreHotMove && pieceVal)
      goto next;
    
    out.push_back();
    {
      DiscriminationInstance& example = out[out.size()-1];
      PairDifference::computeDifference(state, progress.getVal(), 
					nextMove, true, activities, example);
      example.data.push_back(Element(PieceEvalIndex, pieceVal));
    }
#if 0
    if (policy == IGNORE)
#endif
      goto next;
  next:
    ApplyMoveOfTurn::doMove(progress, state, moves[j]);
    state.doMove(moves[j]);
  }
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
