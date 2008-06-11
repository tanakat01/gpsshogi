/* pvGenerator.h
 */
#ifndef GPSSHOGI_EVAL_PVGENERATOR_H
#define GPSSHOGI_EVAL_PVGENERATOR_H

#include "osl/state/numEffectState.h"
#include "osl/stat/average.h"
#include <boost/shared_ptr.hpp>
#include <string>
namespace gpsshogi
{
  class PVFileWriter;
  class Quiesce;
  class Eval;
  /** run in thread */
  class KisenAnalyzer
  {
  public:
    struct RecordConfig
    {
      size_t first, last;
      size_t thread_id;
      const std::string kisen_filename;

      RecordConfig(size_t thread_id, 
		   size_t first, size_t last, const std::string& kisen);
    };
    struct OtherConfig
    {
      /** search window relative to pawn value */
      double window_by_pawn;
      int max_progress, cross_validation_randomness;
      size_t min_rating;
      bool high_rating_only;
      Eval *my_eval;
    };
    struct Result
    {
      double node_count;
      int skip_by_rating;
      osl::stat::Average werrors;
      Result() : node_count(0), skip_by_rating(0)
      {
      }
    };
  protected:
    RecordConfig record;
    OtherConfig config;
    Result *result;
  public:
    KisenAnalyzer(const RecordConfig&, const OtherConfig& , Result *result);
    virtual ~KisenAnalyzer();
    void operator()();
  protected:
    virtual void init();
    virtual void forEachPosition(int record_id, int position_id, 
				 Quiesce& quiesce, osl::NumEffectState& state, osl::Move best_move)=0;
    virtual bool isCrossValidation() const;
  };

  /** run in thread */
  class Validator : public KisenAnalyzer
  {
  public:
    Validator(const RecordConfig&, const OtherConfig& , Result *result);
    ~Validator();  

  protected:
    void forEachPosition(int record_id, int position_id, 
			 Quiesce& quiesce, osl::NumEffectState& state, osl::Move best_move);
    bool isCrossValidation() const;
  };

  /** run in thread */
  class PVGenerator : public KisenAnalyzer
  {
    std::string pv_filename;
    bool selection_by_move_rating;
    boost::shared_ptr<PVFileWriter> pw;
  public:
    PVGenerator(const std::string& pv_base, bool selection_by_move_rating,
		const RecordConfig&, const OtherConfig& , Result *result);
    ~PVGenerator();  

    static const std::string pv_file(const std::string& pv_base, size_t thread_id);
  protected:
    void init();
    void forEachPosition(int record_id, int position_id, 
			 Quiesce& quiesce, osl::NumEffectState& state, osl::Move best_move);
  };
}

#endif /* GPSSHOGI_EVAL_PVGENERATOR_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
