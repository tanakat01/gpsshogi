/*
  $Id: config.h,v 1.2 2003/04/18 04:43:43 shnsk Exp $
 */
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

  std::string get_string( const std::string& key );
  int get_int( const std::string& key );
  void put( const std::string& key , const std::string& value );
};
