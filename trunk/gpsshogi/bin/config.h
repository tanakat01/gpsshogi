/*
  $Id: config.h,v 1.1 2003/04/11 05:48:57 shnsk Exp $
 */
#include <map>


class Config
{
  typedef std::map< std::string , std::string > val_t;
  val_t values;

  std::string getval( const std::string& );
 public:
  Config( int , char* [] );

  std::string get_string( const std::string& key );
  int get_int( const std::string& key );
  void put( const std::string& key , const std::string& value );
};
