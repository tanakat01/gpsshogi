/* recordDb.h
 */
#ifndef GPSSHOGI_RECORDDB_H
#define GPSSHOGI_RECORDDB_H

#include "positionInfo.pb.h"
#include "gpsshogi/dbm/tokyoCabinet.h"
#include "osl/record/miniBoardChar50.h"

class RecordDB
{
  gpsshogi::dbm::TokyoCabinetWrapper db;
public:
  explicit RecordDB(const char *filename)
    : db(filename, HDBOWRITER | HDBOCREAT | HDBOREADER)
  {
  }
  static const std::string makeKey(const osl::SimpleState& state) 
  {
    osl::record::MiniBoardChar50 board(state);
    return board.toString();
  }
  bool get(const std::string& key, PositionInfo& info)
  {
    std::string value;
    if (! db.get(key, value))
      return false;
    info.ParseFromString(value);
    return true;
  }
  bool get(const osl::SimpleState& state, PositionInfo& info) 
  {
    return get(makeKey(state), info);
  }
  bool put(const std::string& key, const PositionInfo& info) 
  {
    std::string value;
    info.SerializeToString(&value);
    return db.put(key, value);
  }
  bool put(const osl::SimpleState& state, const PositionInfo& info) 
  {
    return put(makeKey(state), info);
  }
};

#endif /* GPSSHOGI_RECORDDB_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
