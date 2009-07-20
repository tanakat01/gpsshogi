#ifndef GPSSHOGI_DBM_DBM_H
#define GPSSHOGI_DBM_DBM_H
#include <string>

namespace gpsshogi
{
  namespace dbm
  {
    class DBMWrapper
    {
    public:
      DBMWrapper () { }
      ~DBMWrapper() { }
      virtual bool hasKey(const std::string &key) = 0;
      virtual bool get(const std::string &key, std::string &value) = 0;
      virtual bool put(const std::string &key, const std::string &value) = 0;
    };
  }
}

#endif // GPSSHOGI_DBM_DBM_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
