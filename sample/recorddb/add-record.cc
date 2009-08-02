/* add-record.cc
 */
#include "recordDb.h"
#include "osl/state/numEffectState.h"
#include "osl/apply_move/applyMove.h"
#include "osl/record/kakinoki.h"
#include "osl/record/ki2.h"
#include "osl/record/ki2IOError.h"
#include "osl/record/csaRecord.h"
#include "osl/record/csaIOError.h"
#include <boost/program_options.hpp>
#include <iostream>

namespace po = boost::program_options;
using namespace osl;
using namespace gpsshogi;

void run(RecordDB&, const std::string& filename);
void show_stat(RecordDB&);

int main(int argc, char **argv)
{
  po::options_description options;
  std::vector<std::string> filenames;
  options.add_options()
    ("help,h", "Show help message");
  po::options_description hidden("Hidden options");
  hidden.add_options()
    ("files", po::value<std::vector<std::string> >());
  po::options_description all_options;
  all_options.add(options).add(hidden);
  po::positional_options_description p;
  p.add("files", -1);

  po::variables_map vm;
  try
  {
    po::store(po::command_line_parser(argc, argv).
	      options(all_options).positional(p).run(), vm);
    po::notify(vm);
    if (vm.count("help")) {
      std::cerr << "Usage: " << argv[0] << " [options] files" << std::endl;
      std::cout << options << std::endl;
      return 1;
    }
    filenames = vm["files"].as<std::vector<std::string> >();
  }
  catch (std::exception& e)
  {
    std::cerr << "error in parsing options" << std::endl
	      << e.what() << std::endl;
    std::cerr << options << std::endl;
    return 1;
  }
  RecordDB db("recorddb.tch");
  for (size_t i=0; i<filenames.size(); ++i)
    run(db, filenames[i]);
  // TODO: read filename from cin
  show_stat(db);
}

size_t new_position = 0, overwrite = 0, skip_same_records = 0, added_record = 0;;

void add(RecordDB& db, const NumEffectState& state, Player winner)
{
  std::string key = db.makeKey(state);
  PositionInfo info;
  if (db.get(key, info))
    ++overwrite;
  else
  {
    ++new_position;
    info.set_win(0);
    info.set_loss(0);
    info.set_draw(0);
  }
  if (winner == state.getTurn())
    info.set_win(info.win()+1);
  else
    info.set_loss(info.loss()+1);
  bool success = db.put(key, info);
  if (! success)
    std::cerr << "db write failed\n" << state << winner << "\n";
}

bool have_same_record(RecordDB& db, const NumEffectState& initial, const vector<Move>& moves)
{
  if (moves.size() < 2)
    return true;		// no interest
  NumEffectState state(initial);
  for (size_t i=0; i+1<moves.size(); ++i)
    ApplyMoveOfTurn::doMove(state, moves[i]);
  PositionInfo info;
  if (db.get(state, info))
    return true;
  ApplyMoveOfTurn::doMove(state, moves[moves.size()-1]);
  return db.get(state, info);
}

void run(RecordDB& db, const std::string& filename) 
{
  std::cerr << filename << "\n";
  Record record;
  try 
  {
    if (filename.find(".kif") == filename.size()-4) 
    {
      KakinokiFile file(filename);
      record = file.getRecord();
    } 
    else if (filename.find(".ki2") == filename.size()-4) 
    {
      Ki2File file(filename);
      record = file.getRecord();
    }
    else if (filename.find(".csa") == filename.size()-4) 
    {
      CsaFile file(filename);
      record = file.getRecord();
    }
  }
  catch (std::exception& e)
  {
    std::cerr << filename << " " << e.what() << "\n";    
    return;
  }
  if (record.getResult() == Record::UNKNOWN)
  {
    std::cerr << filename << " game result is unknown\n";
    return;
  }
  if (record.getResult() != Record::BLACK_WIN
      && record.getResult() != Record::WHITE_WIN)
    return;
  const Player winner = (record.getResult() == Record::BLACK_WIN)
    ? BLACK : WHITE;
  vector<Move> moves = record.getMoves();
  NumEffectState state = record.getInitialState();
  if (have_same_record(db, state, moves)) 
  {
    ++skip_same_records;
    return;
  }
  ++added_record;
  add(db, state, winner);
  for (size_t i=0; i<moves.size(); ++i) 
  {
    ApplyMoveOfTurn::doMove(state, moves[i]);
    add(db, state, winner);
  }
}
void show_stat(RecordDB& db)
{
  NumEffectState state;
  PositionInfo info;  
  if (db.get(state, info))
  {
    std::cerr << "initial position " << info.win() << ' ' << info.loss() << ' ' << info.draw() << "\n";
  }
  std::cerr << "added " << added_record << " skip " << skip_same_records << "\n";
  std::cerr << "new position " << new_position << " cached " << overwrite << "\n";
}

// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
