/*
  $Id: config.h,v 1.4 2003/04/30 00:06:19 kaneko Exp $
 */
#include <map>
#include <string>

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
