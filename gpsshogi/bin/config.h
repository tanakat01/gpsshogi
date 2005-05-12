/*
 */
#include <string>
#include <map>

class Config
{
  typedef std::map< std::string , std::string > val_t;
  val_t values;

  std::string getval( const std::string& );
  std::string rcfilename;
 public:
  Config( int , char* [] );
  ~Config();

  std::string get_string( const std::string& key , std::string const& );
  int get_int( const std::string& key , int );
  void put( const std::string& key , const std::string& value );
};
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
