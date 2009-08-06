/* recordDb.h
 */
#ifndef GPSSHOGI_RECORDDB_H
#define GPSSHOGI_RECORDDB_H

#include "positionInfo.pb.h"
#include "gpsshogi/dbm/tokyoCabinet.h"
#include "osl/record/miniBoardChar50.h"
#include <iostream>
class RecordDB
{
  gpsshogi::dbm::TokyoCabinetWrapper db;
public:
  RecordDB(const char *filename, bool readonly)
    : db(filename, readonly ? HDBOREADER : (HDBOWRITER | HDBOCREAT | HDBOREADER))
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
  bool optimize()
  {
    return db.bucketSize() > db.size()*2
      || db.resize(db.size()*2);
  }
};

#endif /* GPSSHOGI_RECORDDB_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
