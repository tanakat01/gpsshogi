/*
 */
#include "osl/stl/string.h"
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

  osl::string get_string( const std::string& key , std::string const& );
  int get_int( const std::string& key , int );
  void put( const std::string& key , const std::string& value );
};
